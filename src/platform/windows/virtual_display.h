#pragma once

#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x00000022
#endif

#include <ddk/d4iface.h>
#include <ddk/d4drvif.h>
#include <sudovda/sudovda.h>

namespace VDISPLAY {
	enum class DRIVER_STATUS {
		UNKNOWN              = 1,
		OK                   = 0,
		FAILED               = -1,
		VERSION_INCOMPATIBLE = -2,
		WATCHDOG_FAILED      = -3
	};

	/**
	 * @brief The SudoVDA adapter device as the Windows PnP manager sees it.
	 */
	struct driver_device_t {
		bool installed = false; ///< A device with the SudoVDA hardware id exists.
		unsigned long status = 0; ///< DN_* flags of the device node.
		unsigned long problem = 0; ///< CM_PROB_* code, meaningful when DN_HAS_PROBLEM is set.
		std::string instance_id; ///< E.g. `ROOT\DISPLAY\0000`.

		/**
		 * @brief Check whether the device is started and has no problem reported.
		 */
		bool running() const;
	};

	/**
	 * @brief What is known about a virtual display that matters for removing it safely.
	 *
	 * SudoVDA 1.10.x crashes its driver host when a display is removed while the driver is still
	 * setting up the swap chain for it (it then deletes a swap chain that no longer exists).
	 * A swap chain is set up when the display becomes part of the desktop and again after every
	 * mode or HDR change. The very first one after the driver (re)started takes seconds, because
	 * the driver has to load the GPU's user mode driver first.
	 */
	struct removal_guard_t {
		using clock = std::chrono::steady_clock;

		clock::time_point created; ///< When the display was added.
		std::optional<clock::time_point> active_since; ///< When the display was first seen as part of the desktop.
		std::optional<clock::time_point> driver_ready_since; ///< When the driver was first seen to have finished a swap chain setup.
		clock::time_point last_change; ///< When the display configuration was last changed by us.
	};

	/// A display has to be part of the desktop for this long before the driver's swap chain for it
	/// counts as complete. Setting one up takes well below 100 ms once the driver is warm.
	constexpr std::chrono::milliseconds removal_active_settle {2000};
	/// Time allowed between the driver showing that a swap chain is set up and it being done with it.
	constexpr std::chrono::milliseconds removal_driver_ready_settle {1000};
	/// A mode or HDR change makes Windows hand the driver a new swap chain.
	constexpr std::chrono::milliseconds removal_change_settle {1500};
	/// A display that never became part of the desktop has no swap chain, stop waiting for one after this.
	constexpr std::chrono::milliseconds removal_inactive_max_wait {10000};
	/// Longest time to wait for the first swap chain of a driver that has just (re)started.
	constexpr std::chrono::milliseconds removal_driver_ready_max_wait {20000};

	/**
	 * @brief Get the earliest point in time at which a display can be removed without racing the driver.
	 * @param guard Timing facts about the display.
	 * @return The earliest safe point in time, possibly in the past.
	 */
	removal_guard_t::clock::time_point earliestSafeRemoval(const removal_guard_t& guard);

	/// How long a removal may be held back at most while streaming is available.
	constexpr std::chrono::milliseconds default_removal_wait {25000};
	/// How long a removal may be held back at most when the application is shutting down.
	constexpr std::chrono::milliseconds shutdown_removal_wait {4000};

	extern HANDLE SUDOVDA_DRIVER_HANDLE;

	LONG getDeviceSettings(const wchar_t* deviceName, DEVMODEW& devMode);
	LONG changeDisplaySettings(const wchar_t* deviceName, int width, int height, int refresh_rate);
	LONG changeDisplaySettings2(const wchar_t* deviceName, int width, int height, int refresh_rate, bool bApplyIsolated=false);
	std::wstring getPrimaryDisplay();
	bool setPrimaryDisplay(const wchar_t* primaryDeviceName);
	bool getDisplayHDRByName(const wchar_t* displayName);
	bool setDisplayHDRByName(const wchar_t* displayName, bool enableAdvancedColor);

	/**
	 * @brief Look up the SudoVDA adapter device and its state.
	 */
	driver_device_t getDriverDevice();

	void closeVDisplayDevice();

	/**
	 * @brief Open the driver, restarting its device first when Windows has it in a failed state.
	 */
	DRIVER_STATUS openVDisplayDevice();
	bool startPingThread(std::function<void()> failCb);
	bool setRenderAdapterByName(const std::wstring& adapterName);
	std::wstring createVirtualDisplay(
		const char* s_client_uid,
		const char* s_client_name,
		uint32_t width,
		uint32_t height,
		uint32_t fps,
		const GUID& guid
	);

	/**
	 * @brief Remove a virtual display.
	 *
	 * The removal is held back until the driver has finished setting up the display, see `removal_guard_t`.
	 *
	 * @param guid The id the display was created with.
	 * @param max_wait The longest time the removal may be held back.
	 * @return `true` when the driver removed the display.
	 */
	bool removeVirtualDisplay(const GUID& guid, std::chrono::milliseconds max_wait = default_removal_wait);

	std::vector<std::wstring> matchDisplay(std::wstring sMatch);
}
