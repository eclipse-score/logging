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

#include "score/mw/log/detail/logcat/logcat_recorder_factory.h"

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

TEST(LogcatRecorderFactoryTest, CreatesTextRecorder)
{
    Configuration config;
    LogcatRecorderFactory factory;
    auto recorder = factory.CreateConcreteLogRecorder(config, score::cpp::pmr::get_default_resource());
    EXPECT_NE(dynamic_cast<const TextRecorder*>(recorder.get()), nullptr);
}

}  // namespace
}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
