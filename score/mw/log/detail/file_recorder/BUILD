# *******************************************************************************
# Copyright (c) 2025 Contributors to the Eclipse Foundation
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
load("@score_baselibs//:bazel/unit_tests.bzl", "cc_unit_test_suites_for_host_and_qnx")
load("@score_tooling//bazel/rules/rules_score:rules_score.bzl", "unit")

COMPILER_WARNING_FEATURES = [
    "treat_warnings_as_errors",
    "additional_warnings",
    "strict_warnings",
]

unit(
    name = "file_recorder_unit",
    scope = [":file_recorder_factory"],
    target_compatible_with = ["@platforms//os:linux"],
    tests = [":unit_test"],
    unit_design = ["//score/mw/log/dependability/software_unit_design:file_recorder_unit_design"],
    visibility = ["//score/mw/log/dependability:__pkg__"],
    implementation = [":file_recorder"],
)

cc_library(
    name = "file_recorder",
    srcs = [
        "dlt_message_builder.cpp",
        "dlt_message_builder.h",
        "dlt_message_builder_types.h",
        "file_recorder.cpp",
    ],
    hdrs = [
        "file_recorder.h",
        "svp_time.h",
    ],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = [
        "//score/mw/log/detail/common:__pkg__",
        "@score_baselibs//score/mw/log/detail:__pkg__",
    ],
    deps = [
        "//score/mw/log/detail/common:dlt_content_formatting",
        "//score/mw/log/detail/common:statistics_reporter",
        "@score_baselibs//score/language/futurecpp",
        "@score_baselibs//score/mw/log:recorder",
        "@score_baselibs//score/mw/log:shared_types",
        "@score_baselibs//score/mw/log/configuration",
        "@score_baselibs//score/mw/log/detail:backend_interface",
        "@score_baselibs//score/mw/log/detail/text_recorder:file_output_backend",
        "@score_baselibs//score/mw/log/detail/text_recorder:message_builder_interface",
        "@score_baselibs//score/os/utils:high_resolution_steady_clock",
        "@score_baselibs//score/quality/compiler_warnings",
        "@score_baselibs//score/static_reflection_with_serialization/serialization",
    ],
)

cc_library(
    name = "file_recorder_factory",
    srcs = [
        "file_recorder_factory.cpp",
    ],
    hdrs = [
        "file_recorder_factory.h",
    ],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = [
        "//score/mw/log/backend:__pkg__",
        "//score/mw/log/detail/common:__pkg__",
        "@score_baselibs//score/mw/log/detail:__pkg__",
    ],
    deps = [
        ":file_recorder",
        "@score_baselibs//score/mw/log:minimal",
        "@score_baselibs//score/mw/log/configuration",
        "@score_baselibs//score/mw/log/detail:initialization_reporter",
        "@score_baselibs//score/mw/log/detail:log_recorder_factory",
    ],
)

cc_test(
    name = "unit_test",
    srcs = [
        "dlt_message_builder_test.cpp",
        "file_recorder_factory_test.cpp",
        "file_recorder_test.cpp",
    ],
    data = [
    ],
    features = COMPILER_WARNING_FEATURES + [
        "aborts_upon_exception",
    ],
    tags = ["unit"],
    deps = [
        ":file_recorder",
        ":file_recorder_factory",
        "//score/mw/log/test/console_logging_environment",
        "@googletest//:gtest_main",
        "@score_baselibs//score/mw/log/detail:backend_mock",
        "@score_baselibs//score/mw/log/detail/text_recorder:file_output_backend",
        "@score_baselibs//score/mw/log/detail/text_recorder:file_output_backend_mocks",
        "@score_baselibs//score/os/mocklib:fcntl_mock",
    ],
)

cc_test(
    name = "log_entry_timestamp_test",
    srcs = [
        "log_entry_timestamp_test.cpp",
    ],
    features = COMPILER_WARNING_FEATURES + [
        "aborts_upon_exception",
    ],
    tags = ["unit"],
    deps = [
        ":file_recorder",
        "@googletest//:gtest_main",
        "@score_baselibs//score/mw/log:minimal",
        "@score_baselibs//score/mw/log/detail:backend_mock",
        "@score_baselibs//score/os/utils:high_resolution_steady_clock",
    ],
)

cc_unit_test_suites_for_host_and_qnx(
    name = "unit_tests",
    cc_unit_tests = [
        ":log_entry_timestamp_test",
        ":unit_test",
    ],
    visibility = [
        "@score_baselibs//score/mw/log/detail:__pkg__",
    ],
)
