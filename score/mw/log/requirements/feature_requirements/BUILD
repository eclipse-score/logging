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

load(
    "@score_tooling//bazel/rules/rules_score:rules_score.bzl",
    "feature_requirements",
    "feature_requirements_spn",
)

feature_requirements(
    name = "feature_requirements",
    srcs = ["feature_requirements.trlc"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = [
        "//score/mw/log/dependability:__subpackages__",
        "//score/mw/log/requirements:__subpackages__",
    ],
    deps = ["//score/mw/log/requirements/assumed_system_requirements"],
)

# Same requirements, read from the rst sources (needs.json) instead of TRLC.
feature_requirements_spn(
    name = "feature_requirements_spn",
    feat_id = "feat__log_and_trace",
    needs = ["@score_platform//:needs_json_file"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = [
        "//score/mw/log/dependability:__subpackages__",
        "//score/mw/log/requirements:__subpackages__",
    ],
    deps = ["//score/mw/log/requirements/assumed_system_requirements:assumed_system_requirements_spn"],
)
