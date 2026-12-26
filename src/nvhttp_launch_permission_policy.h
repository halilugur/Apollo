/**
 * @file src/nvhttp_launch_permission_policy.h
 * @brief Which permission a /launch request needs.
 */
#pragma once

#include "crypto.h"

#include <cstdint>
#include <string_view>

namespace nvhttp::launch_permission_policy {
  /**
   * @brief What a /launch request asks for.
   */
  struct request_t {
    std::int64_t app_id;  ///< Resolved `appid` of the request, 0 when it has none.
    std::string_view app_uuid;  ///< `appuuid` of the request as sent, empty when it has none.
    bool input_only;  ///< The request starts an input only session.
  };

  /**
   * @brief What the host is doing when the request arrives.
   */
  struct host_t {
    std::int64_t running_app_id;  ///< Id of the running app, 0 or less when nothing runs.
    std::string_view running_app_uuid;  ///< UUID of the running app.
    std::int64_t terminate_app_id;  ///< Id of the "terminate" entry, 0 or less when it is not offered.
    std::string_view terminate_app_uuid;  ///< UUID that always means "terminate".
  };

  /**
   * @brief Whether the request ends the running app instead of starting or joining one.
   *
   * This has to match what the /launch handler acts on. The handler terminates for the
   * terminate UUID even when no "terminate" entry is offered, and also when that UUID
   * arrives together with the id of another app.
   */
  constexpr bool is_terminate_request(const request_t &request, const host_t &host) {
    if (request.input_only) {
      return false;
    }
    return (host.terminate_app_id > 0 && request.app_id == host.terminate_app_id) ||
           request.app_uuid == host.terminate_app_uuid;
  }

  /**
   * @brief The permission the client needs for this request.
   *
   * Joining what already runs only takes the permission to view it. Starting an app
   * takes the permission to launch, and so does ending the one that runs: a client
   * that may only watch must not be able to close what someone else is using.
   */
  constexpr crypto::PERM required_permission(const request_t &request, const host_t &host) {
    if (host.running_app_id <= 0 || is_terminate_request(request, host)) {
      return crypto::PERM::launch;
    }

    const bool joins_running_session =
      request.input_only ||
      request.app_id == host.running_app_id ||
      (!request.app_uuid.empty() && request.app_uuid == host.running_app_uuid);

    return joins_running_session ? crypto::PERM::_allow_view : crypto::PERM::launch;
  }
}  // namespace nvhttp::launch_permission_policy
