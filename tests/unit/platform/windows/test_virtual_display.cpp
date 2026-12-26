/**
 * @file tests/unit/platform/windows/test_virtual_display.cpp
 * @brief Test src/platform/windows/virtual_display.*.
 */
#ifdef _WIN32
  #include "../../../tests_common.h"

  #include <src/process.h>

namespace {
  using namespace std::chrono_literals;
  using guard_t = VDISPLAY::removal_guard_t;

  // An arbitrary point in time far away from the clock's epoch
  const guard_t::clock::time_point t0 {guard_t::clock::duration {1h}};

  /**
   * @brief A display that has been in use for a long time on a driver that is warm.
   */
  guard_t used_display() {
    guard_t guard;
    guard.created = t0 - 10min;
    guard.active_since = guard.created + 200ms;
    guard.driver_ready_since = guard.created;
    guard.last_change = guard.created + 2s;
    return guard;
  }
}  // namespace

TEST(VirtualDisplayRemovalGuard, UsedDisplayCanBeRemovedRightAway) {
  EXPECT_LE(VDISPLAY::earliestSafeRemoval(used_display()), t0);
}

TEST(VirtualDisplayRemovalGuard, NewDisplayHasToSettleFirst) {
  guard_t guard;
  guard.created = t0;
  guard.active_since = t0 + 200ms;
  guard.driver_ready_since = t0;
  guard.last_change = t0;

  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), *guard.active_since + VDISPLAY::removal_active_settle);
}

TEST(VirtualDisplayRemovalGuard, ColdDriverIsWaitedFor) {
  // This is the situation right after boot: the display is active, but the driver has not
  // finished its first swap chain yet.
  guard_t guard;
  guard.created = t0;
  guard.active_since = t0 + 200ms;
  guard.last_change = t0;

  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), *guard.active_since + VDISPLAY::removal_driver_ready_max_wait);

  // The driver gets there 4 seconds later
  guard.driver_ready_since = t0 + 4s;
  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), t0 + 4s + VDISPLAY::removal_driver_ready_settle);
}

TEST(VirtualDisplayRemovalGuard, ActiveSettleWinsOverAnEarlyReadyDriver) {
  guard_t guard;
  guard.created = t0;
  guard.active_since = t0 + 1500ms;
  guard.driver_ready_since = t0 + 1600ms;
  guard.last_change = t0;

  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), *guard.active_since + VDISPLAY::removal_active_settle);
}

TEST(VirtualDisplayRemovalGuard, ChangeRightBeforeRemovalIsWaitedOut) {
  // Reverting HDR at the end of a session is such a change
  auto guard = used_display();
  guard.last_change = t0 - 100ms;

  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), guard.last_change + VDISPLAY::removal_change_settle);
}

TEST(VirtualDisplayRemovalGuard, DisplayThatNeverBecameActiveIsGivenUpOn) {
  guard_t guard;
  guard.created = t0;
  guard.last_change = t0;

  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), t0 + VDISPLAY::removal_inactive_max_wait);

  // A driver that is not ready does not extend the wait, there is no swap chain to wait for
  EXPECT_LT(VDISPLAY::earliestSafeRemoval(guard), t0 + VDISPLAY::removal_driver_ready_max_wait);

  guard.last_change = t0 + VDISPLAY::removal_inactive_max_wait;
  EXPECT_EQ(VDISPLAY::earliestSafeRemoval(guard), guard.last_change + VDISPLAY::removal_change_settle);
}

TEST(VirtualDisplayRemovalGuard, WaitFitsIntoTheDefaultLimit) {
  // The longest wait the guard can ask for, measured from the moment the display became active,
  // has to fit into the time a removal may be held back.
  EXPECT_LE(VDISPLAY::removal_driver_ready_max_wait, VDISPLAY::default_removal_wait);
  EXPECT_LE(VDISPLAY::removal_inactive_max_wait, VDISPLAY::default_removal_wait);
  // A shutdown is forced after 10 seconds
  EXPECT_LT(VDISPLAY::shutdown_removal_wait, 10s);
}

TEST(VirtualDisplayDriverDevice, RunningMeansStartedWithoutProblem) {
  VDISPLAY::driver_device_t device;
  EXPECT_FALSE(device.running());

  device.status = DN_STARTED | DN_DRIVER_LOADED;
  EXPECT_FALSE(device.running()) << "A device that is not installed cannot be running";

  device.installed = true;
  EXPECT_TRUE(device.running());

  // What Windows reports after the driver host crashed
  device.status = DN_HAS_PROBLEM;
  device.problem = CM_PROB_FAILED_POST_START;
  EXPECT_FALSE(device.running());

  device.status = DN_STARTED | DN_HAS_PROBLEM;
  EXPECT_FALSE(device.running());

  device.status = DN_DRIVER_LOADED;
  device.problem = 0;
  EXPECT_FALSE(device.running());
}

TEST(VirtualDisplayDriverDevice, LookupFindsInstalledDriver) {
  const auto device = VDISPLAY::getDriverDevice();
  if (!device.installed) {
    GTEST_SKIP() << "The SudoVDA driver is not installed on this system";
  }

  BOOST_LOG(info) << "SudoVDA device [" << device.instance_id << "] status 0x" << std::hex << device.status << std::dec
                  << ", problem code " << device.problem << ", running: " << device.running();

  EXPECT_FALSE(device.instance_id.empty());
  EXPECT_TRUE(device.instance_id.starts_with("ROOT\\")) << device.instance_id;
  EXPECT_NE(device.status, 0UL);
  // A device without a reported problem is either running or was stopped on purpose
  if (device.running()) {
    EXPECT_EQ(device.status & DN_HAS_PROBLEM, 0UL);
  }
}
#endif
