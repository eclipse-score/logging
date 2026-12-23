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

#ifndef LOGGING_SOCKETSERVER_H
#define LOGGING_SOCKETSERVER_H

#include "daemon/dlt_log_server.h"
#include "daemon/message_passing_server.h"
#include "logparser/i_log_parser_factory.h"
#include "score/os/pthread.h"
#include "score/mw/log/configuration/nvconfig.h"
#include "score/mw/log/logging.h"
#include "score/datarouter/datarouter/data_router.h"
#include "score/datarouter/src/persistency/i_persistent_dictionary.h"
#include "unix_domain/unix_domain_server.h"

#include <atomic>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

// Forward declaration for testing
namespace score
{
namespace mw
{
namespace log
{
namespace detail
{
class ConnectMessageFromClient;
}
}  // namespace log
}  // namespace mw
}  // namespace score

#include "score/message_passing/client_factory.h"
#include "score/message_passing/server_factory.h"

namespace score
{
namespace platform
{
namespace datarouter
{

using ServerFactory = score::message_passing::ServerFactory;
using ClientFactory = score::message_passing::ClientFactory;

class SocketServer
{
  public:
    struct PersistentStorageHandlers
    {
        std::function<score::logging::dltserver::PersistentConfig()> load_dlt;
        std::function<void(const score::logging::dltserver::PersistentConfig&)> store_dlt;
        bool is_dlt_enabled{false};
    };

    // A std::nullopt log_channels_path keeps the default path. A std::nullopt
    // nv_config_path falls back to MW_LOG_NV_CONFIG_FILE or the default path
    // (see ResolveNvConfigPath()).
    static void Run(const std::atomic_bool& exit_requested,
                    const bool no_adaptive_runtime,
                    const std::optional<std::string>& log_channels_path = std::nullopt,
                    const std::optional<std::string>& nv_config_path = std::nullopt)
    {
        static SocketServer server;
        server.DoWork(exit_requested, no_adaptive_runtime, log_channels_path, nv_config_path);
    }
    //  static void run(const std::atomic_bool& exit_requested, const bool no_adaptive_runtime);

    /// @internal Test helpers - do not use in production code

    static PersistentStorageHandlers InitializePersistentStorage(
        std::unique_ptr<IPersistentDictionary>& persistent_dictionary);

    static std::unique_ptr<score::logging::dltserver::DltLogServer> CreateDltServer(
        const PersistentStorageHandlers& storage_handlers,
        const std::optional<std::string>& log_channels_path = std::nullopt);

    static std::unique_ptr<score::platform::internal::ILogParserFactory> CreateLogParserFactory(
        score::logging::dltserver::DltLogServer& dlt_server);

    static std::unique_ptr<score::platform::internal::UnixDomainServer::ISession> CreateConfigSession(
        score::logging::dltserver::DltLogServer& dlt_server,
        score::platform::internal::UnixDomainServer::SessionHandle handle);

    static std::function<void(bool)> CreateEnableHandler(DataRouter& router,
                                                         IPersistentDictionary& persistent_dictionary,
                                                         score::logging::dltserver::DltLogServer& dlt_server);

    static std::unique_ptr<score::platform::internal::UnixDomainServer> CreateUnixDomainServer(
        score::logging::dltserver::DltLogServer& dlt_server);

    static std::unique_ptr<score::platform::internal::MessagePassingServer::ISession> CreateMessagePassingSession(
        DataRouter& router,
        score::logging::dltserver::DltLogServer& dlt_server,
        const score::mw::log::NvConfig& nv_config,
        const pid_t client_pid,
        const score::mw::log::detail::ConnectMessageFromClient& conn,
        score::cpp::pmr::unique_ptr<score::platform::internal::daemon::ISessionHandle> handle);

    /// @brief Loads the non-verbose configuration from the path returned by ResolveNvConfigPath().
    static score::mw::log::NvConfig LoadNvConfig(score::mw::log::Logger& stats_logger);

    static score::mw::log::NvConfig LoadNvConfig(score::mw::log::Logger& stats_logger, const std::string& config_path);

    /// @brief Returns the file named by the MW_LOG_NV_CONFIG_FILE environment variable if that file exists,
    /// otherwise /opt/datarouter/etc/class-id.json.
    /// @details A set variable that is empty or names a missing file is reported on stderr.
    [[nodiscard]] static std::string ResolveNvConfigPath();

    static void RunEventLoop(const std::atomic_bool& exit_requested,
                             DataRouter& router,
                             score::logging::dltserver::DltLogServer& dlt_server,
                             score::mw::log::Logger& stats_logger);
    // Testable helper functions
    static void SetThreadName() noexcept;
    static void SetThreadName(score::os::Pthread& pthread_instance) noexcept;
    static std::string ResolveSharedMemoryFileName(const score::mw::log::detail::ConnectMessageFromClient& conn,
                                                   const std::string& appid);

  private:
    void DoWork(const std::atomic_bool& exit_requested,
                const bool no_adaptive_runtime,
                const std::optional<std::string>& log_channels_path,
                const std::optional<std::string>& nv_config_path);
};

}  // namespace datarouter
}  // namespace platform
}  // namespace score

#endif  // LOGGING_SOCKETSERVER_H
