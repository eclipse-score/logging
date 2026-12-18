/********************************************************************************
 * Copyright (c) 2025 Contributors to the Eclipse Foundation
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

#include "score/mw/log/detail/backend_mock.h"
#include "score/mw/log/log_stream_factory.h"
#include "score/mw/log/runtime.h"
#include "score/os/utils/high_resolution_steady_clock.h"

#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>

#include "gtest/gtest.h"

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

using ::testing::Invoke;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

constexpr LogLevel kActiveLogLevel = LogLevel::kError;
constexpr LogLevel kInActiveLogLevel = LogLevel::kInfo;
static_assert(static_cast<std::underlying_type_t<LogLevel>>(kActiveLogLevel) <
                  static_cast<std::underlying_type_t<LogLevel>>(kInActiveLogLevel),
              "Log Level setup for this test makes no sense.");

std::uint64_t SteadyNowInNanoseconds() noexcept
{
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            score::os::HighResolutionSteadyClock::now().time_since_epoch())
            .count());
}

class FileRecorderFixtureWithLogLevelCheck : public testing::Test
{
  public:
    void SetUp() override
    {
        ON_CALL(*backend_, ReserveSlot()).WillByDefault(Return(slot_));
        ON_CALL(*backend_, GetLogRecord(slot_)).WillByDefault(ReturnRef(log_record_));
        const ContextLogLevelMap context_log_level_map{{LoggingIdentifier{context_id_}, kActiveLogLevel}};
        config_.SetContextLogLevel(context_log_level_map);
        recorder_ = std::make_unique<FileRecorder>(config_, std::move(backend_));
    }

    void TearDown() override {}

  protected:
    std::unique_ptr<BackendMock> backend_ = std::make_unique<BackendMock>();
    const std::string_view context_id_ = "DFLT";
    Configuration config_{};
    std::unique_ptr<FileRecorder> recorder_;
    SlotHandle slot_{};
    LogRecord log_record_{};
};

TEST_F(FileRecorderFixtureWithLogLevelCheck, WillObtainSlotForSufficientLogLevel)
{
    RecordProperty("Description",
                   "Verifies that recorder shall returns sufficient slots if it started recording successfully.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto slot = recorder_->StartRecord(context_id_, kActiveLogLevel);
    EXPECT_TRUE(slot.has_value());
}

TEST_F(FileRecorderFixtureWithLogLevelCheck, WillObtainEmptySlotForInsufficentLogLevel)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__inactive_logstream");
    RecordProperty("Description", "Verifies that recorder can not get slots in case of InActive LogLevel.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto slot = recorder_->StartRecord(context_id_, kInActiveLogLevel);
    EXPECT_FALSE(slot.has_value());
}

TEST_F(FileRecorderFixtureWithLogLevelCheck, DisablesOrEnablesLogAccordingToLevel)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__inactive_logstream");
    RecordProperty("Description", "Verifies the ability of enabling or disabling specific log level");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    EXPECT_TRUE(recorder_->IsLogEnabled(kActiveLogLevel, context_id_));
    EXPECT_FALSE(recorder_->IsLogEnabled(kInActiveLogLevel, context_id_));
}

TEST_F(FileRecorderFixtureWithLogLevelCheck, WillObtainEmptySlotsWhenNoSlotsReserved)
{
    RecordProperty("Description", "Recorder shall returns zero slots if no slots were reserved.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    auto backend_mock = std::make_unique<BackendMock>();
    ON_CALL(*backend_mock, ReserveSlot()).WillByDefault(Invoke([]() -> score::cpp::optional<SlotHandle> {
        return {};
    }));

    const auto recorder = std::make_unique<FileRecorder>(config_, std::move(backend_mock));

    const auto slot = recorder->StartRecord(context_id_, kActiveLogLevel);
    EXPECT_FALSE(slot.has_value());
}

class FileRecorderFixture : public ::testing::Test
{
  public:
    void SetUp() override
    {
        EXPECT_CALL(*backend_, ReserveSlot()).WillOnce(Return(slot_));
        EXPECT_CALL(*backend_, FlushSlot(slot_));
        ON_CALL(*backend_, GetLogRecord(slot_)).WillByDefault(ReturnRef(log_record_));
        recorder_ = std::make_unique<FileRecorder>(config_, std::move(backend_));
        recorder_->StartRecord(context_id_, kActiveLogLevel);
    }

    void TearDown() override
    {
        const auto& log_entry = log_record_.GetLogEntry();
        EXPECT_EQ(log_entry.ctx_id.GetStringView(), context_id_);
        EXPECT_EQ(log_entry.log_level, log_level_);
        EXPECT_EQ(log_entry.num_of_args, expected_number_of_arguments_at_teardown_);
        recorder_->StopRecord(slot_);
    }

  protected:
    std::unique_ptr<NiceMock<BackendMock>> backend_ = std::make_unique<NiceMock<BackendMock>>();
    SlotHandle slot_{};
    LogRecord log_record_{};
    LogLevel log_level_ = kActiveLogLevel;
    const std::string_view context_id_ = "DFLT";
    Configuration config_{};
    std::unique_ptr<FileRecorder> recorder_;
    std::uint8_t expected_number_of_arguments_at_teardown_{1};
};

TEST_F(FileRecorderFixture, TooManyArgumentsWillYieldTruncatedLog)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__local_allocation_strategy");
    RecordProperty("Description",
                   "Check that logging more arguments than fit in the local buffer truncates the log instead of "
                   "allocating from the heap.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("lobster-tracing", "MwLog.LocalAllocationStrategy");

    constexpr std::size_t kTypeInfoByteSizeAccordingToSpecification = 4;
    const std::size_t number_of_arguments = log_record_.GetLogEntry().payload.capacity() /
                                            (kTypeInfoByteSizeAccordingToSpecification + sizeof(std::uint32_t));
    for (std::size_t i = 0; i < number_of_arguments + 5; ++i)
    {
        recorder_->Log(SlotHandle{}, std::uint32_t{});
    }
    EXPECT_LE(number_of_arguments, std::numeric_limits<decltype(expected_number_of_arguments_at_teardown_)>::max());
    expected_number_of_arguments_at_teardown_ =
        static_cast<decltype(expected_number_of_arguments_at_teardown_)>(number_of_arguments);
}

TEST_F(FileRecorderFixture, TooLargeSinglePayloadWillYieldTruncatedLog)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__local_allocation_strategy");
    RecordProperty("Description",
                   "Check that a single argument larger than the local buffer is truncated and later arguments are "
                   "dropped instead of allocating from the heap.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    const std::size_t too_big_data_size = log_record_.GetLogEntry().payload.capacity() + 1UL;
    std::vector<char> vec(too_big_data_size);
    std::fill(vec.begin(), vec.end(), 'o');
    recorder_->Log(SlotHandle{}, std::string_view{vec.data(), too_big_data_size});
    recorder_->Log(SlotHandle{}, std::string_view{"xxx"});

    //  Teardown checks if number of arguments is equal to one which means that second argument was ignored due to no
    //  space left in the buffer
}

TEST_F(FileRecorderFixture, LogUint8)
{
    RecordProperty("Description", "FileRecorder can log uint8_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::uint8_t{});
}

TEST_F(FileRecorderFixture, LogBool)
{
    RecordProperty("Description", "FileRecorder can log boolean.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    recorder_->Log(SlotHandle{}, bool{});
}

TEST_F(FileRecorderFixture, LogInt8)
{

    RecordProperty("Description", "FileRecorder can log int8_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::int8_t{});
}

TEST_F(FileRecorderFixture, LogUint16)
{
    RecordProperty("Description", "FileRecorder can log uint16_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::uint16_t{});
}

TEST_F(FileRecorderFixture, LogInt16)
{
    RecordProperty("Description", "FileRecorder can log int16_t");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::int16_t{});
}

TEST_F(FileRecorderFixture, LogUint32)
{
    RecordProperty("Description", "FileRecorder can log uint32_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::uint32_t{});
}

TEST_F(FileRecorderFixture, LogInt32)
{
    RecordProperty("Description", "FileRecorder can log int32_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::int32_t{});
}

TEST_F(FileRecorderFixture, LogUint64)
{
    RecordProperty("Description", "FileRecorder can log uint64_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::uint64_t{});
}

TEST_F(FileRecorderFixture, LogInt64)
{
    RecordProperty("Description", "FileRecorder can log int64_t.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::int64_t{});
}

TEST_F(FileRecorderFixture, LogFloat)
{
    RecordProperty("Description", "FileRecorder can log float.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, float{});
}

TEST_F(FileRecorderFixture, LogDouble)
{
    RecordProperty("Description", "FileRecorder can log double.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, double{});
}

TEST_F(FileRecorderFixture, LogStringView)
{
    RecordProperty("Description", "FileRecorder can log string view.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, std::string_view{"Hello world"});
}

TEST_F(FileRecorderFixture, LogHex8)
{
    RecordProperty("Description", "FileRecorder can log 8-bit values in hex representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogHex8{});
}

TEST_F(FileRecorderFixture, LogHex16)
{
    RecordProperty("Description", "FileRecorder can log 16-bit values in hex representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogHex16{});
}

TEST_F(FileRecorderFixture, LogHex32)
{
    RecordProperty("Description", "FileRecorder can log 32-bit values in hex representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogHex32{});
}

TEST_F(FileRecorderFixture, LogHex64)
{
    RecordProperty("Description", "FileRecorder can log 64-bit values in hex representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogHex64{});
}

TEST_F(FileRecorderFixture, LogBin8)
{
    RecordProperty("Description", "FileRecorder can log 8-bit values in bin representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogBin8{});
}

TEST_F(FileRecorderFixture, LogBin16)
{
    RecordProperty("Description", "FileRecorder can log 16-bit values in bin representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogBin16{});
}

TEST_F(FileRecorderFixture, LogBin32)
{
    RecordProperty("Description", "FileRecorder can log 32-bit values in bin representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogBin32{});
}

TEST_F(FileRecorderFixture, LogBin64)
{
    RecordProperty("Description", "FileRecorder can log 64-bit values in bin representation.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    recorder_->Log(SlotHandle{}, LogBin64{});
}

TEST_F(FileRecorderFixture, LogRawBuffer)
{
    RecordProperty("Description", "FileRecorder can log raw buffer.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    recorder_->Log(SlotHandle{}, LogRawBuffer{"raw", 3});
}

TEST_F(FileRecorderFixture, LogSlog2Message)
{
    RecordProperty("Description", "FileRecorder can log LogSlog2Message.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    recorder_->Log(SlotHandle{}, LogSlog2Message{11, "slog message"});
}

TEST(FileRecorderTests, FileRecorderShouldClearSlotOnStart)
{
    RecordProperty("Description", "Recorder should clean slots before reuse.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Test setup is here since we cannot reuse the fixture here because we have a specific construction use case.
    Configuration config{};
    config.SetDefaultLogLevel(kActiveLogLevel);
    auto backend = std::make_unique<NiceMock<BackendMock>>();
    ON_CALL(*backend, ReserveSlot()).WillByDefault(Return(SlotHandle{}));
    LogRecord log_record{};
    ON_CALL(*backend, GetLogRecord(testing::_)).WillByDefault(ReturnRef(log_record));
    auto recorder = std::make_unique<FileRecorder>(config, std::move(backend));

    // Simulate the case that a slot already contains data from a previous message.
    constexpr auto kContext = "ctx0";
    recorder->StartRecord(kContext, kActiveLogLevel);
    const auto payload = std::string_view{"Hello world"};
    recorder->Log(SlotHandle{}, payload);
    recorder->StopRecord(SlotHandle{});

    // Expect that the previous data is cleared.
    recorder->StartRecord(kContext, kActiveLogLevel);
    EXPECT_EQ(log_record.GetVerbosePayload().GetSpan().size(), 0);
    EXPECT_EQ(log_record.GetLogEntry().num_of_args, 0);
}

class FileRecorderLogEntryTimestampFixture : public ::testing::Test
{
  public:
    void SetUp() override
    {
        config_.SetDefaultLogLevel(kActiveLogLevel);
        ON_CALL(*backend_, ReserveSlot()).WillByDefault(Return(slot_));
        ON_CALL(*backend_, GetLogRecord(slot_)).WillByDefault(ReturnRef(log_record_));
        recorder_ = std::make_unique<FileRecorder>(config_, std::move(backend_));
        // Keep the recorder installed by the global test environment so it can be restored after the test.
        previous_recorder_ = &Runtime::GetRecorder();
        Runtime::SetRecorder(recorder_.get());
    }

    void TearDown() override
    {
        Runtime::SetRecorder(previous_recorder_);
    }

  protected:
    std::unique_ptr<NiceMock<BackendMock>> backend_ = std::make_unique<NiceMock<BackendMock>>();
    const std::string_view context_id_ = "DFLT";
    Configuration config_{};
    std::unique_ptr<FileRecorder> recorder_;
    Recorder* previous_recorder_{nullptr};
    SlotHandle slot_{};
    LogRecord log_record_{};
};

TEST_F(FileRecorderLogEntryTimestampFixture, LogStreamShallAttachNonZeroTimestamps)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__timestamp_local");
    RecordProperty("Description",
                   "Verifies that creating a LogStream on the FileRecorder attaches non-zero steady and system "
                   "timestamps to the log entry.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    {
        LogStreamFactory::GetStream(kActiveLogLevel, context_id_) << "test message";
    }

    const auto& log_entry = log_record_.GetLogEntry();
    EXPECT_NE(log_entry.timestamp_steady_nsec, 0U)
        << "LogEntry shall have a non-zero steady timestamp after logging via LogStream.";
    EXPECT_NE(log_entry.timestamp_system_nsec, 0U)
        << "LogEntry shall have a non-zero system timestamp after logging via LogStream.";
}

TEST_F(FileRecorderLogEntryTimestampFixture, LogStreamTimestampShallReflectCreationTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__timestamp_local");
    RecordProperty("Description",
                   "Verifies that the timestamp attached via LogStream on the FileRecorder is captured at creation "
                   "time, not later.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto before = SteadyNowInNanoseconds();

    std::uint64_t timestamp_at_creation{};
    {
        auto stream{LogStreamFactory::GetStream(kActiveLogLevel, context_id_)};
        const auto after_creation = SteadyNowInNanoseconds();
        timestamp_at_creation = log_record_.GetLogEntry().timestamp_steady_nsec;
        EXPECT_GE(timestamp_at_creation, before)
            << "Steady timestamp shall not precede the time before LogStream creation.";
        EXPECT_LE(timestamp_at_creation, after_creation)
            << "Steady timestamp shall already be present immediately after LogStream creation.";
        stream << "test message";
    }

    EXPECT_EQ(log_record_.GetLogEntry().timestamp_steady_nsec, timestamp_at_creation)
        << "Steady timestamp shall remain unchanged through logging and destruction.";
}

}  // namespace
}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
