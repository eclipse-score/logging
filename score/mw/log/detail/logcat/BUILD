# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("//:score/mw/common_features.bzl", "COMPILER_WARNING_FEATURES")

cc_library(
    name = "logcat_backend",
    srcs = ["logcat_backend.cpp"],
    hdrs = ["logcat_backend.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    target_compatible_with = ["@platforms//os:android"],
    visibility = [
        "//score/mw/log:__subpackages__",
        "@score_baselibs//score/mw/log:__subpackages__",
    ],
    deps = [
        "@score_baselibs//score/mw/log/detail:backend_interface",
        "@score_baselibs//score/mw/log/detail:circular_allocator",
        "@score_baselibs//score/os:android_log",
    ],
)

cc_library(
    name = "logcat_recorder_factory",
    srcs = ["logcat_recorder_factory.cpp"],
    hdrs = ["logcat_recorder_factory.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    target_compatible_with = ["@platforms//os:android"],
    visibility = [
        "//score/mw/log:__subpackages__",
        "@score_baselibs//score/mw/log:__subpackages__",
    ],
    deps = [
        ":logcat_backend",
        "@score_baselibs//score/mw/log/detail:log_recorder_factory",
        "@score_baselibs//score/mw/log/detail/text_recorder",
    ],
)

cc_test(
    name = "logcat_backend_test",
    srcs = ["logcat_backend_test.cpp"],
    tags = ["unit"],
    target_compatible_with = ["@platforms//os:android"],
    deps = [
        ":logcat_backend",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
        "@score_baselibs//score/mw/log/configuration",
        "@score_baselibs//score/os/mocklib:android_log_mock",
    ],
)

cc_test(
    name = "logcat_recorder_factory_test",
    srcs = ["logcat_recorder_factory_test.cpp"],
    tags = ["unit"],
    target_compatible_with = ["@platforms//os:android"],
    deps = [
        ":logcat_recorder_factory",
        "@googletest//:gtest",
        "@googletest//:gtest_main",
    ],
)
