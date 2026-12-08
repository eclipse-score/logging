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

/// Only testing additional corner cases here, the Reader is mostly already tested through behavior tests in
/// wait_free_linear_writer.cpp.

#include "score/mw/log/detail/wait_free_producer_queue/linear_control_block.h"

#include "score/utility.hpp"

#include <gtest/gtest.h>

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

TEST(LinearControlBlock, LengthExceedingMaxThresholdShouldReturnTruncated)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__index_size_checking");
    RecordProperty("Description",
                   "Check that DoBytesFitInRemainingCapacity rejects an offset one past the end of the buffer.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr auto kBufferSize = 5UL;
    std::vector<score::mw::log::detail::Byte> buffer(kBufferSize);
    auto data = score::cpp::span<score::mw::log::detail::Byte>(buffer.data(),
                                                      static_cast<score::mw::log::detail::SpanLength>(buffer.size()));

    const auto invalid_offset = kBufferSize + 1UL;
    constexpr auto kArbitraryBytesCount = 2UL;

    ASSERT_FALSE(DoBytesFitInRemainingCapacity(data, invalid_offset, kArbitraryBytesCount));
}

TEST(LinearControlBlockTests, BytesShallNotFitInRemainingCCapacityIfOffsetBiggerThanTheBufferSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__index_size_checking");
    RecordProperty(
        "Description",
        "Verify that the bytes can't fit in the remaining capacity in case the offset is bigger than the buffer size.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    // When offset is biggeer than the buffer size.
    const score::cpp::span<score::mw::log::detail::Byte> buffer;
    constexpr score::mw::log::detail::Length kOffsetBiggerThanBufferSize{10U};

    constexpr score::mw::log::detail::Length kSingleByte{1U};

    // Shall return false.
    EXPECT_FALSE(score::mw::log::detail::DoBytesFitInRemainingCapacity(buffer, kOffsetBiggerThanBufferSize, kSingleByte));
}

}  // namespace

}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
