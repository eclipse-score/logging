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

#ifndef SCORE_DATAROUTER_SRC_APPLICATIONS_OPTIONS_H
#define SCORE_DATAROUTER_SRC_APPLICATIONS_OPTIONS_H

#include <cstdint>
#include <optional>
#include <string>

namespace score
{
namespace logging
{
namespace options
{

/*
Deviation from Rule M3-2-3:
- A type, object or function that is used in multiple translation units shall
be declared in one and only one file.
Justification:
- It's false positive. There's no other declaration of class Options anywhere.
*/
// coverity[autosar_cpp14_m3_2_3_violation : FALSE]
class Options
{
  public:
    // NOLINTNEXTLINE(modernize-avoid-c-arrays): C style array is needed as it has to have main style arguments.
    static bool Parse(std::int32_t argc, char* const argv[]);
    static Options& Get();

    bool DoNothing() const
    {
        return do_nothing_;
    }
    bool PrintVersion() const
    {
        return print_version_;
    }
    bool Verbose() const
    {
        return verbose_;
    }
    bool NoAdaptiveRuntime() const
    {
        return no_adaptive_runtime_;
    }

    // Override for the channel configuration file (log-channels.json). Holds a
    // value only when --config was provided; std::nullopt keeps the built-in
    // default path.
    const std::optional<std::string>& ConfigPath() const
    {
        return config_path_;
    }

    // Override for the non-verbose configuration file (class-id.json). Holds a
    // value only when --nv-config was provided; std::nullopt falls back to
    // MW_LOG_NV_CONFIG_FILE or the default path.
    const std::optional<std::string>& NvConfigPath() const
    {
        return nv_config_path_;
    }

  private:
    Options();
    Options(const Options&) = delete;
    Options(Options&&) = delete;
    Options& operator=(const Options&) = delete;
    Options& operator=(Options&&) = delete;

    bool do_nothing_;
    bool print_version_;
    bool verbose_;
    bool no_adaptive_runtime_;
    std::optional<std::string> config_path_;
    std::optional<std::string> nv_config_path_;
};

}  // namespace options
}  // namespace logging
}  // namespace score

#endif  // SCORE_DATAROUTER_SRC_APPLICATIONS_OPTIONS_H
