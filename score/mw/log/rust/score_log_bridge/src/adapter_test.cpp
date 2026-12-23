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

#include "score/mw/log/recorder_mock.h"

#include <gtest/gtest.h>
#include <array>
#include <string_view>

extern "C" score::mw::log::LogLevel recorder_log_level(const score::mw::log::Recorder* recorder,
                                                       const char* context,
                                                       std::size_t context_size);

namespace
{

TEST(RecorderLogLevelTest, UsesProvidedContextLength)
{
    score::mw::log::RecorderMock recorder;
    constexpr char context[] = "ABCDX";
    for (const std::size_t size : {4U, 2U, 0U})
    {
        SCOPED_TRACE(size);
        EXPECT_CALL(recorder, IsLogEnabled(score::mw::log::LogLevel::kVerbose, std::string_view(context, size)))
            .WillOnce(::testing::Return(true));
        EXPECT_EQ(recorder_log_level(&recorder, context, size), score::mw::log::LogLevel::kVerbose);
    }
}

TEST(RecorderLogLevelTest, AcceptsUnterminatedFourByteContext)
{
    score::mw::log::RecorderMock recorder;
    constexpr std::array<char, 4> context{'A', 'B', 'C', 'D'};
    EXPECT_CALL(recorder, IsLogEnabled(score::mw::log::LogLevel::kVerbose, std::string_view("ABCD")))
        .WillOnce(::testing::Return(true));
    EXPECT_EQ(recorder_log_level(&recorder, context.data(), context.size()), score::mw::log::LogLevel::kVerbose);
}

}  // namespace
