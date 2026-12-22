///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Loader.h
/// Description  :  Addon loader component.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>
#include <windows.h>

#include "Core/Logging/LogChannel.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "LdrAddonBase.h"
#include "LdrNotify.h"

namespace Raidcore::Engine
{
	/* Scan interval without directory change notifications, and while they arrive (symlink targets and missed events). */
	constexpr const std::chrono::seconds LOADER_POLL_INTERVAL     = std::chrono::seconds(5);
	constexpr const std::chrono::seconds LOADER_FALLBACK_INTERVAL = std::chrono::seconds(60);

	/* ReadDirectoryChangesW fails with ERROR_INVALID_PARAMETER above 64 KB on network shares. */
	constexpr const size_t LOADER_WATCH_BUFFER_SIZE = 64 * 1024;

	/* Quiet period after the last change notification before scanning, so files still being written are not loaded. */
	constexpr const std::chrono::milliseconds LOADER_SETTLE_DELAY = std::chrono::milliseconds(500);

	/* First rescan delay of a file that cannot be read. Doubles per retry that still cannot read it, up to LOADER_FALLBACK_INTERVAL. */
	constexpr const std::chrono::seconds LOADER_BUSY_RETRY_DELAY = std::chrono::seconds(2);

	/* How long shutdown waits for all addons to unload, before it abandons the ones still unloading. */
	constexpr const std::chrono::seconds LOADER_SHUTDOWN_TIMEOUT = std::chrono::seconds(5);

	///----------------------------------------------------------------------------------------------------
	/// LoaderBusyFile_t Struct
	/// 	Retry backoff of a file that could not be read.
	///----------------------------------------------------------------------------------------------------
	struct LoaderBusyFile_t
	{
		std::chrono::milliseconds             Delay;
		std::chrono::steady_clock::time_point Due;
	};

	///----------------------------------------------------------------------------------------------------
	/// CLoader Class
	///----------------------------------------------------------------------------------------------------
	class CLoader
		: public Core::ILogChannel
		, public ILoaderNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Starts watching and scanning the directory right away.
		///----------------------------------------------------------------------------------------------------
		CLoader(std::filesystem::path aDirectory);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CLoader();

		///----------------------------------------------------------------------------------------------------
		/// RegisterType:
		/// 	Registers the factory creating addons from files with the extension (e.g. L".dll").
		/// 	Files without a registered extension are ignored; registering queues a scan, which picks up
		/// 	the files of the new type. Registering an extension twice asserts; release builds replace the factory.
		///----------------------------------------------------------------------------------------------------
		void RegisterType(std::wstring aExtension, IADDON_FACTORY aFactoryFunction);

		///----------------------------------------------------------------------------------------------------
		/// Shutdown:
		/// 	Stops the scan schedule and the directory watcher, waits for a running scan, then destroys and
		/// 	thereby unloads every addon. Addons still unloading after LOADER_SHUTDOWN_TIMEOUT are logged
		/// 	and leaked; returns false then, as their threads may still call into any service.
		///----------------------------------------------------------------------------------------------------
		bool Shutdown();

		///----------------------------------------------------------------------------------------------------
		/// NotifyChanges:
		/// 	Notifies that something in the addon directory changed. Queues a scan.
		///----------------------------------------------------------------------------------------------------
		void NotifyChanges();

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Loads the addon matching the signature.
		///----------------------------------------------------------------------------------------------------
		void LoadSafe(std::filesystem::path aPath);

		///----------------------------------------------------------------------------------------------------
		/// Unload:
		/// 	Unloads the addon matching the signature.
		///----------------------------------------------------------------------------------------------------
		void UnloadSafe(std::filesystem::path aPath);

		///----------------------------------------------------------------------------------------------------
		/// UninstallSafe:
		/// 	Queues the uninstall of the addon at the path.
		///----------------------------------------------------------------------------------------------------
		void UninstallSafe(std::filesystem::path aPath);

		///----------------------------------------------------------------------------------------------------
		/// GetOwner:
		/// 	Returns the owner of the passed address, or nullptr.
		///----------------------------------------------------------------------------------------------------
		IAddon* GetOwner(void* aAddress) const;

		///----------------------------------------------------------------------------------------------------
		/// GetRunning:
		/// 	Returns the addon with the signature whose module is loaded, or nullptr. Unlike IsLoaded, this
		/// 	includes an addon that is still in its load routine.
		///----------------------------------------------------------------------------------------------------
		IAddon* GetRunning(uint32_t aSignature) const;

		///----------------------------------------------------------------------------------------------------
		/// IsTrackedSafe:
		/// 	Returns true, if the provided signature is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTrackedSafe(uint32_t aSignature, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// IsTrackedSafe:
		/// 	Returns true, if the provided path is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTrackedSafe(std::filesystem::path aPath, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// GetDirectory:
		/// 	Returns the directory the loader watches.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// IsTrackedSafe:
		/// 	Returns true, if the provided MD5 is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTrackedSafe(MD5_t aMD5, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// GetAddons:
		/// 	Returns all tracked addons.
		///----------------------------------------------------------------------------------------------------
		std::vector<IAddon*> GetAddons() const;

		private:
		std::filesystem::path                            Directory;

		std::mutex                                       FSMutex;
		HANDLE                                           WatchDirectory = INVALID_HANDLE_VALUE;
		HANDLE                                           WatchStopEvent = nullptr;
		std::thread                                      WatchThread;
		
		std::atomic<bool>                                IsRunning      = false;
		std::atomic<bool>                                IsScanQueued   = false;

		std::mutex                                       ScheduleMutex;

		/* Held for a whole scan, notifications and deletes included, so Shutdown never deletes an addon under it. */
		std::mutex                                       ScanMutex;
		std::shared_ptr<Clockwork::ScheduledTask>        ScanSchedule;
		std::shared_ptr<Clockwork::ScheduledTask>        RetrySchedule;

		mutable std::mutex                               Mutex;

		std::unordered_map<std::wstring, IADDON_FACTORY> Factories;
		std::vector<IAddon*>                             Addons;
		std::map<std::filesystem::path, LoaderBusyFile_t> BusyFiles;

		///----------------------------------------------------------------------------------------------------
		/// InitDirectoryUpdates:
		/// 	Starts the directory watcher and the scan schedule, and queues the initial scan.
		/// 	Only the first call has an effect.
		///----------------------------------------------------------------------------------------------------
		void InitDirectoryUpdates();

		///----------------------------------------------------------------------------------------------------
		/// DeinitDirectoryUpdates:
		/// 	Stops the directory watcher and releases its handles.
		///----------------------------------------------------------------------------------------------------
		void DeinitDirectoryUpdates();

		///----------------------------------------------------------------------------------------------------
		/// Watch:
		/// 	Watcher thread. Waits for change records of the addon directory and queues a scan once changes to
		/// 	files of a registered type settled. Returns on stop, or on error after switching to the poll interval.
		///----------------------------------------------------------------------------------------------------
		void Watch();

		///----------------------------------------------------------------------------------------------------
		/// SetScanInterval:
		/// 	Replaces the recurring scan with one at the interval.
		///----------------------------------------------------------------------------------------------------
		void SetScanInterval(std::chrono::milliseconds aInterval);

		///----------------------------------------------------------------------------------------------------
		/// RequestScan:
		/// 	Queues a scan on Clockwork unless one is already queued.
		///----------------------------------------------------------------------------------------------------
		void RequestScan();

		///----------------------------------------------------------------------------------------------------
		/// RequestRetryScan:
		/// 	Queues a scan at aDue, unless one is already pending at or before it.
		///----------------------------------------------------------------------------------------------------
		void RequestRetryScan(std::chrono::steady_clock::time_point aDue);

		///----------------------------------------------------------------------------------------------------
		/// UpdateBusyFiles:
		/// 	Replaces BusyFiles with the files that could not be read this scan. A new one is due after
		/// 	LOADER_BUSY_RETRY_DELAY, one still unreadable at its due time doubles its delay.
		/// 	Returns the earliest due time, or time_point::max() if none. Call with Mutex held.
		///----------------------------------------------------------------------------------------------------
		std::chrono::steady_clock::time_point UpdateBusyFiles(const std::vector<std::filesystem::path>& aBusy);

		///----------------------------------------------------------------------------------------------------
		/// GetFactory:
		/// 	Returns the factory registered for the extension of the path, or nullptr.
		///----------------------------------------------------------------------------------------------------
		const IADDON_FACTORY* GetFactory(const std::filesystem::path& aPath) const;

		///----------------------------------------------------------------------------------------------------
		/// CreateAddon:
		/// 	Creates and tracks an addon for the path. Returns nullptr if no type is registered for it.
		///----------------------------------------------------------------------------------------------------
		IAddon* CreateAddon(const std::filesystem::path& aPath);

		///----------------------------------------------------------------------------------------------------
		/// IsValid:
		/// 	Returns true if the provided addon path is valid for loading.
		///----------------------------------------------------------------------------------------------------
		bool IsValid(const std::filesystem::path& aPath);

		///----------------------------------------------------------------------------------------------------
		/// ProcessChanges:
		/// 	Scans the addon directory once and processes new, changed, moved and deleted addons.
		/// 	Files still being written or unreadable are skipped and retried.
		///----------------------------------------------------------------------------------------------------
		void ProcessChanges();

		///----------------------------------------------------------------------------------------------------
		/// RemoveAddons:
		/// 	The one way addons are deleted. Destroys addons already taken out of Addons, then raises
		/// 	OnAddonDestroying and deletes each. With a deadline, an addon still unloading then is logged
		/// 	and leaked, and false is returned. Call without holding Mutex: a running action may call back.
		///----------------------------------------------------------------------------------------------------
		bool RemoveAddons(const std::vector<IAddon*>& aAddons, std::optional<std::chrono::steady_clock::time_point> aDeadline = std::nullopt);

		///----------------------------------------------------------------------------------------------------
		/// IsTracked:
		/// 	Returns true if the provided signature is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTracked(uint32_t aSignature, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// IsTracked:
		/// 	Returns true if the provided path is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTracked(std::filesystem::path aPath, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// IsTracked:
		/// 	Returns true if the provided MD5 is an already tracked addon.
		/// 	[optional] aAddon: Do not compare against the provided addon.
		///----------------------------------------------------------------------------------------------------
		bool IsTracked(MD5_t aMD5, IAddon* aAddon = nullptr) const;

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Loads the addon matching the signature.
		///----------------------------------------------------------------------------------------------------
		void Load(std::filesystem::path aPath);

		///----------------------------------------------------------------------------------------------------
		/// Unload:
		/// 	Unloads the addon matching the signature.
		///----------------------------------------------------------------------------------------------------
		void Unload(std::filesystem::path aPath);

		///----------------------------------------------------------------------------------------------------
		/// Uninstall:
		/// 	Queues the uninstall of the addon at the path.
		///----------------------------------------------------------------------------------------------------
		void Uninstall(std::filesystem::path aPath);
	};
}
