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
    "component_requirements",
    "component_requirements_spn",
)

component_requirements(
    name = "component_requirements",
    srcs = ["component_requirements.trlc"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = [
        "//score/mw/log/dependability:__subpackages__",
        "//score/mw/log/requirements:__subpackages__",
    ],
    deps = ["//score/mw/log/requirements/feature_requirements"],
)

# Same requirements, read from docs/components/mw_log/requirements (needs.json) instead of TRLC.
component_requirements_spn(
    name = "component_requirements_spn",
    comp_id = "comp__mw_log_backend",
    needs = ["//:needs_json_file"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = [
        "//score/mw/log/dependability:__subpackages__",
        "//score/mw/log/requirements:__subpackages__",
    ],
)
