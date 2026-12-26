/**
 * @brief The permission a /launch request needs, in particular when it ends the running app.
 * Only the decision is covered here; the NVHTTP handler, its transport and the process
 * lifecycle are not linked.
 */
#include "src/nvhttp_launch_permission_policy.h"

#include <gtest/gtest.h>

namespace policy = nvhttp::launch_permission_policy;
using crypto::PERM;

namespace {
  constexpr std::string_view terminate_uuid = "E16CBE1B-295D-4632-9A76-EC4180C857D3";
  constexpr std::string_view running_uuid = "11111111-1111-4111-8111-111111111111";
  constexpr std::string_view other_uuid = "22222222-2222-4222-8222-222222222222";
  constexpr std::int64_t running_id = 1234;
  constexpr std::int64_t other_id = 5678;
  constexpr std::int64_t terminate_id = 9999;

  /// A host that streams `running_id` and does not offer a "terminate" entry (the default).
  constexpr policy::host_t host_without_terminate_entry {running_id, running_uuid, 0, terminate_uuid};
  /// The same host with the "terminate" entry that input only mode adds.
  constexpr policy::host_t host_with_terminate_entry {running_id, running_uuid, terminate_id, terminate_uuid};
  /// A host that runs nothing.
  constexpr policy::host_t idle_host {0, {}, 0, terminate_uuid};

  // The decision is usable in constant expressions.
  static_assert(policy::required_permission({running_id, running_uuid, false}, host_without_terminate_entry) == PERM::_allow_view);
  static_assert(policy::required_permission({running_id, terminate_uuid, false}, host_without_terminate_entry) == PERM::launch);
}  // namespace

TEST(NvhttpLaunchPermissionPolicy, JoiningTheRunningAppOnlyNeedsView) {
  EXPECT_EQ(policy::required_permission({running_id, {}, false}, host_without_terminate_entry), PERM::_allow_view);
  EXPECT_EQ(policy::required_permission({0, running_uuid, false}, host_without_terminate_entry), PERM::_allow_view);
  EXPECT_EQ(policy::required_permission({running_id, running_uuid, false}, host_with_terminate_entry), PERM::_allow_view);
}

TEST(NvhttpLaunchPermissionPolicy, AnInputOnlySessionBesideARunningAppOnlyNeedsView) {
  EXPECT_EQ(policy::required_permission({other_id, {}, true}, host_with_terminate_entry), PERM::_allow_view);
}

TEST(NvhttpLaunchPermissionPolicy, StartingAnAppNeedsLaunch) {
  EXPECT_EQ(policy::required_permission({other_id, other_uuid, false}, idle_host), PERM::launch);
  EXPECT_EQ(policy::required_permission({other_id, other_uuid, false}, host_without_terminate_entry), PERM::launch);
  // With nothing running there is no session to join, not even an input only one.
  EXPECT_EQ(policy::required_permission({other_id, {}, true}, idle_host), PERM::launch);
}

TEST(NvhttpLaunchPermissionPolicy, TheTerminateEntryNeedsLaunch) {
  const policy::request_t request {terminate_id, terminate_uuid, false};
  EXPECT_TRUE(policy::is_terminate_request(request, host_with_terminate_entry));
  EXPECT_EQ(policy::required_permission(request, host_with_terminate_entry), PERM::launch);
}

/**
 * The terminate UUID ends the running app whatever id accompanies it. Sent together with
 * the id of the running app it used to pass as "joining the running app".
 */
TEST(NvhttpLaunchPermissionPolicy, TheTerminateUuidWithTheRunningAppIdNeedsLaunch) {
  const policy::request_t request {running_id, terminate_uuid, false};

  EXPECT_TRUE(policy::is_terminate_request(request, host_without_terminate_entry));
  EXPECT_EQ(policy::required_permission(request, host_without_terminate_entry), PERM::launch);

  EXPECT_TRUE(policy::is_terminate_request(request, host_with_terminate_entry));
  EXPECT_EQ(policy::required_permission(request, host_with_terminate_entry), PERM::launch);
}

/**
 * The id of the "terminate" entry ends the running app too. Sent together with the UUID
 * of the running app it used to pass as "joining the running app".
 */
TEST(NvhttpLaunchPermissionPolicy, TheTerminateIdWithTheRunningAppUuidNeedsLaunch) {
  const policy::request_t request {terminate_id, running_uuid, false};

  EXPECT_TRUE(policy::is_terminate_request(request, host_with_terminate_entry));
  EXPECT_EQ(policy::required_permission(request, host_with_terminate_entry), PERM::launch);
}

TEST(NvhttpLaunchPermissionPolicy, AnIdOfZeroIsNotTheTerminateEntryWhenNoneIsOffered) {
  // Without a "terminate" entry its id is 0 or less; a request without an app id must not match it.
  EXPECT_FALSE(policy::is_terminate_request({0, running_uuid, false}, host_without_terminate_entry));
  EXPECT_FALSE(policy::is_terminate_request({-1, running_uuid, false}, policy::host_t {running_id, running_uuid, -1, terminate_uuid}));
}

TEST(NvhttpLaunchPermissionPolicy, AnInputOnlyRequestIsNeverATerminateRequest) {
  // The handler does not reach its terminate branch for input only sessions.
  EXPECT_FALSE(policy::is_terminate_request({other_id, terminate_uuid, true}, host_with_terminate_entry));
}
