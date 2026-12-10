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
#include "score/mw/log/detail/file_recorder/file_recorder.h"

#include "score/mw/log/detail/circular_allocator.h"
#include "score/mw/log/detail/file_recorder/dlt_message_builder.h"
#include "score/mw/log/detail/text_recorder/file_output_backend.h"

#include "score/os/mocklib/fcntl_mock.h"
#include "score/os/mocklib/unistdmock.h"

#include "score/expected.hpp"

#include "gtest/gtest.h"

#include <string>
#include <vector>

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
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::Return;

class FileRecorderWriteToFileTest : public ::testing::Test
{
  public:
    void SetUp() override
    {
        memory_resource_ = score::cpp::pmr::get_default_resource();

        auto fcntl_mock = score::cpp::pmr::make_unique<score::os::FcntlMock>(memory_resource_);
        EXPECT_CALL(*fcntl_mock, fcntl(kFileDescriptor, score::os::Fcntl::Command::kFileGetStatusFlags))
            .WillOnce(Return(score::os::Fcntl::Open{}));
        EXPECT_CALL(*fcntl_mock, fcntl(kFileDescriptor, score::os::Fcntl::Command::kFileSetStatusFlags, _))
            .WillOnce(Return(score::cpp::expected_blank<score::os::Error>{}));

        auto unistd_mock = score::cpp::pmr::make_unique<score::os::UnistdMock>(memory_resource_);
        unistd_mock_ptr_ = unistd_mock.get();

        auto allocator = std::make_unique<CircularAllocator<LogRecord>>(kPoolSize);
        auto message_builder = std::make_unique<DltMessageBuilder>(kEcuId);

        auto backend = std::make_unique<FileOutputBackend>(
            std::move(message_builder),
            kFileDescriptor,
            std::move(allocator),
            std::move(fcntl_mock),
            std::move(unistd_mock));

        Configuration config{};
        config.SetDefaultLogLevel(LogLevel::kError);
        recorder_ = std::make_unique<FileRecorder>(config, std::move(backend));
    }

  protected:
    static constexpr std::int32_t kFileDescriptor = 42;
    static constexpr std::size_t kPoolSize = 4;
    static constexpr auto kEcuId = std::string_view{"TECU"};

    score::cpp::pmr::memory_resource* memory_resource_ = nullptr;
    score::os::UnistdMock* unistd_mock_ptr_ = nullptr;
    std::unique_ptr<FileRecorder> recorder_;
    std::vector<char> written_data_;
};

TEST_F(FileRecorderWriteToFileTest, LogMessageShallBeWrittenToFile)
{
    RecordProperty("FullyVerifies", "comp_req__log__write_to_local_file");
    RecordProperty("ASIL", "QM");
    RecordProperty("Description",
                   "Verifies that logging a message through the FileRecorder causes data to be written "
                   "to the file descriptor via the file output backend.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    EXPECT_CALL(*unistd_mock_ptr_, write(kFileDescriptor, _, _))
        .WillRepeatedly(DoAll(
            Invoke([this](const std::int32_t, const void* buf, const size_t count) {
                const auto* data = static_cast<const char*>(buf);
                written_data_.insert(written_data_.end(), data, data + count);
            }),
            [](const std::int32_t, const void*, const size_t count)
                -> score::cpp::expected<ssize_t, score::os::Error> {
                return static_cast<ssize_t>(count);
            }));

    constexpr auto kContext = "CTX1";
    const auto slot = recorder_->StartRecord(kContext, LogLevel::kError);
    ASSERT_TRUE(slot.has_value());

    recorder_->Log(slot.value(), std::string_view{"hello from file recorder"});
    recorder_->StopRecord(slot.value());

    EXPECT_FALSE(written_data_.empty())
        << "FileRecorder shall write log data to the file descriptor when the file backend is used.";
}

}  // namespace
}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
