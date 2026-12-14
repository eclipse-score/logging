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
#include "gtest/gtest.h"

#include "score/mw/log/configuration/configuration.h"
#include "score/mw/log/detail/logcat/logcat_backend.h"
#include "score/os/mocklib/mock_android_log.h"

#include <android/log.h>

#include <limits>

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

using ::testing::_;
using ::testing::StrEq;

TEST(LogcatBackendTest, ForwardsFormattedMessageAndPriority)
{
    Configuration config;
    auto mock = score::cpp::pmr::make_unique<score::os::MockAndroidLog>(score::cpp::pmr::get_default_resource());
    auto* mock_ptr = mock.get();
    EXPECT_CALL(*mock_ptr, write(ANDROID_LOG_VERBOSE, StrEq("MyApp"), StrEq("MyApp,MyCt: Hello")));

    LogcatBackend backend(config.GetNumberOfSlots(), LogRecord{config.GetSlotSizeInBytes()}, "MyApp", std::move(mock));
    const auto slot = backend.ReserveSlot();
    ASSERT_TRUE(slot.has_value());
    auto& entry = backend.GetLogRecord(slot.value()).GetLogEntry();
    entry.ctx_id = LoggingIdentifier("MyCt");
    entry.log_level = LogLevel::kVerbose;
    entry.payload = ByteVector{'H', 'e', 'l', 'l', 'o'};
    backend.FlushSlot(slot.value());
}

TEST(LogcatBackendTest, DoesNotForwardOffLevel)
{
    Configuration config;
    auto mock = score::cpp::pmr::make_unique<score::os::MockAndroidLog>(score::cpp::pmr::get_default_resource());
    auto* mock_ptr = mock.get();
    EXPECT_CALL(*mock_ptr, write(_, _, _)).Times(0);

    LogcatBackend backend(config.GetNumberOfSlots(), LogRecord{config.GetSlotSizeInBytes()}, "App", std::move(mock));
    const auto slot = backend.ReserveSlot();
    ASSERT_TRUE(slot.has_value());
    backend.GetLogRecord(slot.value()).GetLogEntry().log_level = LogLevel::kOff;
    backend.FlushSlot(slot.value());
}

TEST(LogcatBackendTest, CropsIdentifiers)
{
    Configuration config;
    auto mock = score::cpp::pmr::make_unique<score::os::MockAndroidLog>(score::cpp::pmr::get_default_resource());
    auto* mock_ptr = mock.get();
    EXPECT_CALL(*mock_ptr, write(ANDROID_LOG_DEBUG, StrEq("12345"), StrEq("12345,4567: ")));

    LogcatBackend backend(config.GetNumberOfSlots(), LogRecord{config.GetSlotSizeInBytes()}, "12345", std::move(mock));
    const auto slot = backend.ReserveSlot();
    ASSERT_TRUE(slot.has_value());
    auto& entry = backend.GetLogRecord(slot.value()).GetLogEntry();
    entry.ctx_id = LoggingIdentifier("45678");
    entry.log_level = LogLevel::kDebug;
    backend.FlushSlot(slot.value());
}

}  // namespace
}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
