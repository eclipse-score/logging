/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
#include "score/mw/log/detail/logcat/logcat_backend.h"

#include <android/log.h>
#include <algorithm>
#include <limits>
#include <string>

namespace score
{
namespace mw
{
namespace log
{
namespace detail
{

namespace
{

std::size_t CheckTheMaxCapacity(const std::size_t capacity) noexcept
{
    return capacity <= std::numeric_limits<SlotIndex>::max() ? capacity
                                                              : static_cast<std::size_t>(std::numeric_limits<SlotIndex>::max());
}

enum class AndroidLogPriority : std::int32_t
{
    kFatal = ANDROID_LOG_FATAL,
    kError = ANDROID_LOG_ERROR,
    kWarning = ANDROID_LOG_WARN,
    kInfo = ANDROID_LOG_INFO,
    kDebug = ANDROID_LOG_DEBUG,
    kVerbose = ANDROID_LOG_VERBOSE,
    kInvalid = -1
};

constexpr AndroidLogPriority ConvertLogLevel(const LogLevel level) noexcept
{
    switch (level)
    {
        case LogLevel::kVerbose:
            return AndroidLogPriority::kVerbose;
        case LogLevel::kDebug:
            return AndroidLogPriority::kDebug;
        case LogLevel::kInfo:
            return AndroidLogPriority::kInfo;
        case LogLevel::kWarn:
            return AndroidLogPriority::kWarning;
        case LogLevel::kError:
            return AndroidLogPriority::kError;
        case LogLevel::kFatal:
            return AndroidLogPriority::kFatal;
        case LogLevel::kOff:
        default:
            return AndroidLogPriority::kInvalid;
    }
}

}  // namespace

LogcatBackend::LogcatBackend(const std::size_t number_of_slots,
                             const LogRecord& initial_slot_value,
                             const std::string_view app_id,
                             score::cpp::pmr::unique_ptr<score::os::AndroidLog> android_log_instance) noexcept
    : Backend::Backend(),
      app_id_{app_id.data(), app_id.size()},
      buffer_{CheckTheMaxCapacity(number_of_slots), initial_slot_value},
      android_log_instance_{std::move(android_log_instance)}
{
}

score::cpp::optional<SlotHandle> LogcatBackend::ReserveSlot() noexcept
{
    const auto& slot = buffer_.AcquireSlotToWrite();
    if (slot.has_value() && slot.value() < std::numeric_limits<SlotIndex>::max())
    {
        return SlotHandle{static_cast<SlotIndex>(slot.value())};
    }
    return {};
}

LogRecord& LogcatBackend::GetLogRecord(const SlotHandle& slot) noexcept
{
    return buffer_.GetUnderlyingBufferFor(static_cast<std::size_t>(slot.GetSlotOfSelectedRecorder()));
}

void LogcatBackend::FlushSlot(const SlotHandle& slot) noexcept
{
    auto& log_entry =
        buffer_.GetUnderlyingBufferFor(static_cast<std::size_t>(slot.GetSlotOfSelectedRecorder())).GetLogEntry();
    constexpr std::size_t kMaxIdLength{4U};
    const auto app_id_length = std::min(kMaxIdLength, app_id_.size());
    const auto ctx_id_length = std::min(kMaxIdLength, log_entry.ctx_id.GetStringView().size());
    const auto payload_length = std::min(std::numeric_limits<std::size_t>::max() / 2U, log_entry.payload.size());

    const auto priority = ConvertLogLevel(log_entry.log_level);
    if (priority != AndroidLogPriority::kInvalid)
    {
        std::string message;
        message.reserve(app_id_length + ctx_id_length + payload_length + 4U);
        message.append(app_id_.data(), app_id_length);
        message += ',';
        message.append(log_entry.ctx_id.GetStringView().data(), ctx_id_length);
        message += ": ";
        message.append(log_entry.payload.data(), payload_length);
        android_log_instance_->write(static_cast<std::int32_t>(priority), app_id_.c_str(), message.c_str());
    }

    buffer_.ReleaseSlot(static_cast<std::size_t>(slot.GetSlotOfSelectedRecorder()));
}

}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
