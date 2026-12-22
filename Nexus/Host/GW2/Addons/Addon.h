///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addon.h
/// Description  :  Addon implementation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <queue>

#include "AddConst.h"
#include "AddEnum.h"
#include "AddNotify.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "Host/GW2/Addons/Config/Config.h"
#include "Host/GW2/Addons/Definitions/AddonDefV1.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Loader/LdrAddonBase.h"
#include "Engine/Loader/Loader.h"
#include "Engine/Networking/HttpClientPool.h"
#include "Host/GW2/ArcDPS/ArcExtensionDef.h"
#include "Core/Logging/LogChannel.h"
#include "Services/Async/Clockwork/Clockwork.h"

namespace Raidcore::GW2
{
	class CAddon;
	class CAddonDispatcher;
	class CBuildInfo;
	class CMumbleReader;

	///----------------------------------------------------------------------------------------------------
	/// AddonActionQueue_t Struct
	/// 	Shared with the Clockwork tasks draining it, so a task starting after the addon was destroyed
	/// 	finds no owner instead of a dangling pointer.
	///----------------------------------------------------------------------------------------------------
	struct AddonActionQueue_t
	{
		std::mutex               Mutex;
		std::condition_variable  ConVar;               /* Signals the end of a drain. */
		std::queue<EAddonAction> Actions;
		CAddon*                  Owner      = nullptr; /* nullptr once the addon is destroyed.            */
		CAddonDispatcher*        Dispatcher = nullptr; /* Dispatches the drain once addons are ready.     */
		bool                     IsQueued   = false;   /* A drain task is queued or running.               */
		bool                     IsDraining = false;   /* A drain task is executing actions right now.     */
	};

	///----------------------------------------------------------------------------------------------------
	/// CAddon Class
	///----------------------------------------------------------------------------------------------------
	class CAddon : public Core::ILogChannel, public virtual Engine::IAddon, public IAddonStateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CAddon(
			std::filesystem::path        aLocation,
			const std::filesystem::path& aTempDirectory,
			Engine::CLoader*             aLoader,
			Engine::CEventApi*           aEventApi,
			Engine::CHttpClientPool*     aHttpClients,
			CConfigMgr*                  aConfigMgr,
			CAddonDispatcher*            aDispatcher,
			CMumbleReader*               aMumbleReader,
			CBuildInfo*                  aBuildInfo
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CAddon() override;

		///----------------------------------------------------------------------------------------------------
		/// GetSignature:
		/// 	Returns the unique signature of the addon.
		///----------------------------------------------------------------------------------------------------
		uint32_t GetSignature() override;

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the name of the addon.
		///----------------------------------------------------------------------------------------------------
		std::string GetName() override;

		///----------------------------------------------------------------------------------------------------
		/// GetAuthor:
		/// 	Returns the author of the addon.
		///----------------------------------------------------------------------------------------------------
		std::string GetAuthor();

		///----------------------------------------------------------------------------------------------------
		/// GetDescription:
		/// 	Returns the description of the addon.
		///----------------------------------------------------------------------------------------------------
		std::string GetDescription();

		///----------------------------------------------------------------------------------------------------
		/// GetVersion:
		/// 	Returns the version of the addon.
		///----------------------------------------------------------------------------------------------------
		std::string GetVersion();

		///----------------------------------------------------------------------------------------------------
		/// GetAPIVersion:
		/// 	Returns the API revision the addon requested, 0 if unknown.
		///----------------------------------------------------------------------------------------------------
		uint32_t GetAPIVersion();

		///----------------------------------------------------------------------------------------------------
		/// GetConfig:
		/// 	Returns the config of the addon.
		///----------------------------------------------------------------------------------------------------
		Config_t* GetConfig();

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Loads the addon.
		///----------------------------------------------------------------------------------------------------
		void Load() override;

		///----------------------------------------------------------------------------------------------------
		/// Unload:
		/// 	Unloads the addon.
		///----------------------------------------------------------------------------------------------------
		void Unload() override;

		///----------------------------------------------------------------------------------------------------
		/// Uninstall:
		/// 	Uninstalls the addon.
		///----------------------------------------------------------------------------------------------------
		void Uninstall() override;

		///----------------------------------------------------------------------------------------------------
		/// Inspect:
		/// 	Queues re-reading the file after it changed on disk while unloaded.
		///----------------------------------------------------------------------------------------------------
		void Inspect() override;

		///----------------------------------------------------------------------------------------------------
		/// Destroy:
		/// 	Drops pending actions and queues unloading the addon for good.
		///----------------------------------------------------------------------------------------------------
		void Destroy() override;

		///----------------------------------------------------------------------------------------------------
		/// WaitDestroyed:
		/// 	Waits until the queued Destroy finished, at most until aDeadline. Also true if its drain has not
		/// 	started yet, e.g. parked before the dispatcher was ready: the destructor then runs it.
		///----------------------------------------------------------------------------------------------------
		bool WaitDestroyed(std::chrono::steady_clock::time_point aDeadline) override;

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdate:
		/// 	Checks if an update is available.
		/// 	Unless scheduled, applies it in Automatic mode and notifies OnAddonUpdateChecked when done.
		///----------------------------------------------------------------------------------------------------
		void CheckUpdate(bool aIsScheduled = false);

		///----------------------------------------------------------------------------------------------------
		/// CheckAndUpdate:
		/// 	Checks for an update and applies a found one, whatever the update mode.
		/// 	Notifies OnAddonCheckedAndUpdated when done.
		///----------------------------------------------------------------------------------------------------
		void CheckAndUpdate();

		///----------------------------------------------------------------------------------------------------
		/// Update:
		/// 	Updates the addon and notifies OnAddonUpdateChecked, if it was updated.
		///----------------------------------------------------------------------------------------------------
		void Update();

		///----------------------------------------------------------------------------------------------------
		/// RequestUpdate:
		/// 	Queues the update an addon with the Self provider found for itself. The update mode decides whether
		/// 	it is applied, like for an update found by a scheduled check.
		///----------------------------------------------------------------------------------------------------
		void RequestUpdate(std::string aUpdateURL);

		///----------------------------------------------------------------------------------------------------
		/// HasInterface:
		/// 	Returns true if the current module supports the passed interface.
		///----------------------------------------------------------------------------------------------------
		bool HasInterface(EAddonInterfaces aInterface) const;

		///----------------------------------------------------------------------------------------------------
		/// IsDuplicate:
		/// 	Checks if this addon is a duplicate.
		///----------------------------------------------------------------------------------------------------
		bool IsDuplicate();

		///----------------------------------------------------------------------------------------------------
		/// IsRunningAction:
		/// 	Returns true, if the addon is currently performing an action.
		///----------------------------------------------------------------------------------------------------
		bool IsRunningAction() const;

		///----------------------------------------------------------------------------------------------------
		/// IsDestroying:
		/// 	Returns true, if the addon is currently being destroyed.
		///----------------------------------------------------------------------------------------------------
		bool IsDestroying() const;

		///----------------------------------------------------------------------------------------------------
		/// GetRunningAction:
		/// 	Returns the action currently being performed, or None.
		///----------------------------------------------------------------------------------------------------
		EAddonAction GetRunningAction() const;

		///----------------------------------------------------------------------------------------------------
		/// IsFileLocked:
		/// 	Returns true, if the file on disk is locked and cannot be removed.
		///----------------------------------------------------------------------------------------------------
		bool IsFileLocked() const;

		///----------------------------------------------------------------------------------------------------
		/// IsStateLocked:
		/// 	Returns true, if the addon can no longer be loaded or unloaded.
		///----------------------------------------------------------------------------------------------------
		bool IsStateLocked() const;

		///----------------------------------------------------------------------------------------------------
		/// IsMissingRequirements:
		/// 	Returns true, if the addon interface is missing requirements for loading.
		///----------------------------------------------------------------------------------------------------
		bool IsMissingRequirements() const;

		///----------------------------------------------------------------------------------------------------
		/// GetLoadError:
		/// 	Returns why the last load failed, None unless the addon is in the LoadError state.
		///----------------------------------------------------------------------------------------------------
		ELoadError GetLoadError() const;

		///----------------------------------------------------------------------------------------------------
		/// IsUninstalled:
		/// 	Returns true, if the addon was uninstalled.
		///----------------------------------------------------------------------------------------------------
		bool IsUninstalled() const;

		///----------------------------------------------------------------------------------------------------
		/// IsUpdateAvailable:
		/// 	Returns true, if an update is available.
		///----------------------------------------------------------------------------------------------------
		bool IsUpdateAvailable() const;

		///----------------------------------------------------------------------------------------------------
		/// IsCheckingForUpdates:
		/// 	Returns true, if an update check is queued or running.
		///----------------------------------------------------------------------------------------------------
		bool IsCheckingForUpdates() const;

		///----------------------------------------------------------------------------------------------------
		/// IsVersionDisabled:
		/// 	Returns true, if the specific addon version was disabled.
		///----------------------------------------------------------------------------------------------------
		bool IsVersionDisabled() const;

		///----------------------------------------------------------------------------------------------------
		/// SupportsLoading:
		/// 	Returns true, if the addon is loadable.
		///----------------------------------------------------------------------------------------------------
		bool SupportsLoading() const;

		///----------------------------------------------------------------------------------------------------
		/// SupportsUpdates:
		/// 	Returns true, if the addon is updateable.
		///----------------------------------------------------------------------------------------------------
		bool SupportsUpdates() const;

		///----------------------------------------------------------------------------------------------------
		/// SupportsPreReleases:
		/// 	Returns the true if the set provider supports pre-releases.
		///----------------------------------------------------------------------------------------------------
		bool SupportsPreReleases() const;

		///----------------------------------------------------------------------------------------------------
		/// GetProjectPageURL:
		/// 	Returns the project page of the set url, if applicable.
		///----------------------------------------------------------------------------------------------------
		std::string GetProjectPageURL() const;

		private:
		std::filesystem::path            TempDirectory;
		Engine::CLoader*                 Loader               = nullptr;
		Engine::CEventApi*               EventApi             = nullptr;
		Engine::CHttpClientPool*         HttpClients          = nullptr;
		CConfigMgr*              ConfigMgr            = nullptr;
		CMumbleReader*           MumbleReader         = nullptr;
		CBuildInfo*              BuildInfo            = nullptr;

		EAddonInterfaces         ModuleInterfaces     = EAddonInterfaces::None;
		EAddonFlags              Flags                = EAddonFlags::None;
		std::atomic<EAddonAction> RunningAction       = EAddonAction::None;
		std::atomic<bool>         IsUpdateCheckQueued = false;
		std::atomic<ELoadError>   LoadError           = ELoadError::None;

		Config_t*                Config               = nullptr;

		AddonDefV1_t*            NexusAddonDefV1      = {};
		GW2::ArcDPS::ExtensionDef_t*       ArcExtensionDef      = {};
		/* AlAddonDef_t*            AlAddonDef           = {}; */

		std::shared_ptr<AddonActionQueue_t>       ActionQueue;
		std::shared_ptr<Clockwork::ScheduledTask> UpdateSchedule;

		/* Only used by actions, which never run concurrently. */
		bool                     HasReadInterfaces    = false;
		uint32_t                 LoadRetries          = 0;

		/* Guarded by ActionQueue->Mutex. */
		std::shared_ptr<Clockwork::ScheduledTask> LoadRetrySchedule;
		std::string              RequestedUpdateURL;

		long long                LastCheckedTimestamp = 0;
		std::filesystem::path    UpdateLocal;
		std::string              UpdateRemote;
		std::string              UpdateRemoteSHA256;  /* Lowercase hex, verified after download if set. */
		int64_t                  UpdateRemoteSize     = 0;

		///----------------------------------------------------------------------------------------------------
		/// QueueAction:
		/// 	Queues an action. Actions of one addon run in order, one at a time, on Clockwork.
		///----------------------------------------------------------------------------------------------------
		void QueueAction(EAddonAction aAction);

		///----------------------------------------------------------------------------------------------------
		/// QueueAction:
		/// 	Queues an action and dispatches a drain task unless one is already queued or running.
		/// 	Does nothing once the owner is destroyed.
		///----------------------------------------------------------------------------------------------------
		static void QueueAction(const std::shared_ptr<AddonActionQueue_t>& aQueue, EAddonAction aAction, const Clockwork::CancellationToken* aToken = nullptr);

		///----------------------------------------------------------------------------------------------------
		/// DrainActions:
		/// 	Runs the queued actions until the queue is empty or the owner is destroyed. Run by a Clockwork task,
		/// 	and by the destructor to finish a drain that has not started.
		///----------------------------------------------------------------------------------------------------
		static void DrainActions(const std::shared_ptr<AddonActionQueue_t>& aQueue);

		///----------------------------------------------------------------------------------------------------
		/// RunAction:
		/// 	Performs a single action.
		///----------------------------------------------------------------------------------------------------
		void RunAction(EAddonAction aAction);

		///----------------------------------------------------------------------------------------------------
		/// SetAddonDef:
		/// 	Copies the addon definition and derives an unset update provider from its update link.
		///----------------------------------------------------------------------------------------------------
		void SetAddonDef(const AddonDefV1_t& aAddonDef);

		///----------------------------------------------------------------------------------------------------
		/// LoadInternal:
		/// 	Loads the addon.
		///----------------------------------------------------------------------------------------------------
		void LoadInternal();

		///----------------------------------------------------------------------------------------------------
		/// FailLoad:
		/// 	Sets the LoadError state with its reason.
		///----------------------------------------------------------------------------------------------------
		void FailLoad(ELoadError aReason);

		///----------------------------------------------------------------------------------------------------
		/// ClearLoadError:
		/// 	Leaves the LoadError state, the next load attempt judges the addon again.
		///----------------------------------------------------------------------------------------------------
		void ClearLoadError();

		///----------------------------------------------------------------------------------------------------
		/// UnloadInternal:
		/// 	Unloads the addon.
		///----------------------------------------------------------------------------------------------------
		void UnloadInternal();

		///----------------------------------------------------------------------------------------------------
		/// UninstallInternal:
		/// 	Uninstalls the addon.
		///----------------------------------------------------------------------------------------------------
		void UninstallInternal();

		///----------------------------------------------------------------------------------------------------
		/// InspectInternal:
		/// 	Updates MD5 and interfaces of an unloaded addon whose file changed, then loads it if the user
		/// 	wants it loaded. Loaded addons are reloaded instead.
		///----------------------------------------------------------------------------------------------------
		void InspectInternal();

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdateInternal:
		/// 	Checks if an update is available. Applies the update mode, if scheduled.
		/// 	Returns false, if the check did not run or failed.
		///----------------------------------------------------------------------------------------------------
		bool CheckUpdateInternal(bool aIsScheduled = false);

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdateOnDemand:
		/// 	Checks for an update, applies it in Automatic mode and notifies OnAddonUpdateChecked.
		///----------------------------------------------------------------------------------------------------
		void CheckUpdateOnDemand();

		///----------------------------------------------------------------------------------------------------
		/// OnUpdateChecked:
		/// 	Applies the update mode to a found update: updates, or notifies in Notify mode.
		///----------------------------------------------------------------------------------------------------
		void OnUpdateChecked();

		///----------------------------------------------------------------------------------------------------
		/// UpdateRequestedInternal:
		/// 	Makes the requested URL the available update and applies the update mode.
		/// 	Ignored, unless the provider is Self.
		///----------------------------------------------------------------------------------------------------
		void UpdateRequestedInternal();

		///----------------------------------------------------------------------------------------------------
		/// UpdateBeforeFirstLoad:
		/// 	Checks for an update and applies it, if the addon is about to load, updates automatically and its
		/// 	module is not mapped anymore.
		///----------------------------------------------------------------------------------------------------
		void UpdateBeforeFirstLoad();

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdateViaGitHub:
		/// 	Updates via GitHub. Returns false, if the releases could not be fetched.
		///----------------------------------------------------------------------------------------------------
		bool CheckUpdateViaGitHub();

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdateViaLibrary:
		/// 	Checks the addon against the latest releases the addon library lists for its signature.
		/// 	Returns false if it is not listed or has no installable release, so the caller falls back to the provider.
		///----------------------------------------------------------------------------------------------------
		bool CheckUpdateViaLibrary();

		///----------------------------------------------------------------------------------------------------
		/// CheckUpdateViaDirect:
		/// 	Updates via direct download. Returns false, if the MD5 could not be fetched.
		///----------------------------------------------------------------------------------------------------
		bool CheckUpdateViaDirect();

		///----------------------------------------------------------------------------------------------------
		/// UpdateInternal:
		/// 	Updates the addon via remote or local.
		///----------------------------------------------------------------------------------------------------
		void UpdateInternal();

		///----------------------------------------------------------------------------------------------------
		/// ApplyLocalUpdate:
		/// 	Applies the update from local file, returns true if successful.
		///----------------------------------------------------------------------------------------------------
		bool ApplyLocalUpdate();

		///----------------------------------------------------------------------------------------------------
		/// DownloadUpdate:
		/// 	Downloads the update, returns true if successful.
		///----------------------------------------------------------------------------------------------------
		bool DownloadUpdate();

		///----------------------------------------------------------------------------------------------------
		/// EnumInterfaces:
		/// 	Enumerates the addon interfaces associated with the file.
		/// 	Sets HasReadInterfaces to false if the file could not be read for now.
		///----------------------------------------------------------------------------------------------------
		const EAddonInterfaces& EnumInterfaces();

		///----------------------------------------------------------------------------------------------------
		/// ReadAddonDef:
		/// 	Loads the module to copy its Nexus addon definition. Sets FileLocked if it stays mapped afterwards.
		/// 	Returns false if the module could not be loaded or does not provide GetAddonDef.
		/// 	aIsTransient: Set to true if loading failed for a reason that may pass (e.g. an antivirus scan).
		///----------------------------------------------------------------------------------------------------
		bool ReadAddonDef(bool& aIsTransient);

		///----------------------------------------------------------------------------------------------------
		/// RetryLoad:
		/// 	Queues another Load after a delay that doubles with every attempt, or gives up after the last one.
		///----------------------------------------------------------------------------------------------------
		void RetryLoad(const char* aReason);

		///----------------------------------------------------------------------------------------------------
		/// CancelLoadRetry:
		/// 	Cancels a pending load retry. Safe from any thread.
		///----------------------------------------------------------------------------------------------------
		void CancelLoadRetry();

		///----------------------------------------------------------------------------------------------------
		/// ShouldLoad:
		/// 	Determines whether Load should be called.
		///----------------------------------------------------------------------------------------------------
		bool ShouldLoad();

		///----------------------------------------------------------------------------------------------------
		/// ShouldUpdate:
		/// 	Determines whether Update should be called.
		///----------------------------------------------------------------------------------------------------
		bool ShouldUpdate();

		///----------------------------------------------------------------------------------------------------
		/// IsVolatileDisabled:
		/// 	Returns true, if the addon is volatile, the game updated since its last load and no block is
		/// 	recorded yet. ShouldLoad records the block in DisableVersion.
		///----------------------------------------------------------------------------------------------------
		bool IsVolatileDisabled() const;
	};
}
