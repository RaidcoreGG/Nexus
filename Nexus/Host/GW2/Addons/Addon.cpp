///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addon.cpp
/// Description  :  Addon implementation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addon.h"

#include <algorithm>
#include <assert.h>
#include <chrono>
#include <format>
#include <psapi.h>
#include <regex>
#include <thread>
#include <windows.h>

#include "Host/GW2/Addons/AddProvider.h"
#include "Host/GW2/Addons/API/ApiBuilder.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Host/GW2/Addons/AddonDispatcher.h"
#include "Host/GW2/ArcDPS/ArcApi.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "Engine/Cleanup/RefCleanerContext.h"
#include "Core/Platform/Common/Path.h"
#include "Core/Platform/Windows/Exe/ExeExports.h"
#include "Host/GW2/Build/BuildInfo.h"
#include "Core/Platform/Windows/Exe/ExeModule.h"
#include "Core/Platform/Common/Crypt.h"
#include "Core/Platform/Common/File.h"
#include "Core/Basics/Str.h"
#include "Core/Platform/Common/Time.h"
#include "Core/Networking/Url.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"
#include "Core/Platform/Windows/Exe/ExeGuard.h"

#define SCHEDULED_UPDATE_TIMEOUT                 1800
#define SCHEDULED_UPDATE_TIMEOUT_VERSIONDISABLED 300

/* How often a scheduled update check is queued. CheckUpdateInternal only checks after one of the timeouts above,
 * ticking well below both keeps a check from slipping by a whole interval. */
constexpr const std::chrono::seconds ADDON_UPDATE_CHECK_INTERVAL = std::chrono::seconds(60);

namespace Raidcore::GW2
{
	/* Doubles per attempt, about a minute in total: Defender's cloud block can hold a new file for that long. */
	static constexpr std::chrono::seconds ADDON_LOAD_RETRY_DELAY    = std::chrono::seconds(1);
	static constexpr uint32_t             ADDON_LOAD_RETRY_ATTEMPTS = 6;

	/* ArcDPS starts no more callbacks of a removed extension, but does not wait for the running ones. */
	static constexpr std::chrono::milliseconds ARC_CALLBACK_GRACE = std::chrono::milliseconds(250);

	static std::string GetFileNameUTF8(const std::filesystem::path& aPath)
	{
		std::u8string name = aPath.filename().u8string();
		return std::string(name.begin(), name.end());
	}

	static bool IsTransientLoadError(DWORD aError)
	{
		switch (aError)
		{
			case ERROR_ACCESS_DENIED:
			case ERROR_SHARING_VIOLATION:
			case ERROR_LOCK_VIOLATION:
			{
				return true;
			}
			default:
			{
				return false;
			}
		}
	}

	CAddon::CAddon(
		std::filesystem::path        aLocation,
		const std::filesystem::path& aTempDirectory,
		Engine::CLoader*             aLoader,
		Engine::CEventApi*           aEventApi,
		Engine::CHttpClientPool*     aHttpClients,
		ArcDPS::CArcApi*             aArcApi,
		CConfigMgr*                  aConfigMgr,
		CAddonDispatcher*            aDispatcher,
		CMumbleReader*               aMumbleReader,
		CBuildInfo*                  aBuildInfo
	) : Core::ILogChannel("Addon")
	{
		this->Location = aLocation;
		this->MD5 = Core::Crypt::MD5FromFile(aLocation);

		this->TempDirectory = aTempDirectory;
		this->Loader = aLoader;
		this->EventApi = aEventApi;
		this->HttpClients = aHttpClients;
		this->ArcApi = aArcApi;
		this->ConfigMgr = aConfigMgr;
		this->MumbleReader = aMumbleReader;
		this->BuildInfo = aBuildInfo;

		this->ActionQueue = std::make_shared<AddonActionQueue_t>();
		this->ActionQueue->Owner = this;
		this->ActionQueue->Dispatcher = aDispatcher;

		/* Before the first action, else an extension could miss that ArcDPS became ready. */
		this->INotifyHandler<ArcDPS::IArcStateNotifyHandler>::Attach();

		/* Does the initial enumerate addon interfaces and raises a create event. */
		this->QueueAction(EAddonAction::Create);

		this->UpdateSchedule = Clockwork::Schedule(ADDON_UPDATE_CHECK_INTERVAL, [queue = this->ActionQueue](Clockwork::CancellationToken aToken)
		{
			CAddon::QueueAction(queue, EAddonAction::CheckUpdateScheduled);
		}, std::chrono::steady_clock::now() + ADDON_UPDATE_CHECK_INTERVAL);
	}

	CAddon::~CAddon()
	{
		this->INotifyHandler<ArcDPS::IArcStateNotifyHandler>::Detach();
		this->UpdateSchedule->Cancel();

		/* The loader queued Destroy before the delete. Waits for a worker that is draining, otherwise drains here,
		   so it never waits on a task that has not started. */
		CAddon::DrainActions(this->ActionQueue);

		assert(this->ActionQueue->Owner == nullptr);

		if (this->NexusAddonDefV1)
		{
			delete this->NexusAddonDefV1;
		}
	}

	uint32_t CAddon::GetSignature()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->Signature;
		}

		const std::lock_guard<std::mutex> lock(this->ArcExtensionMutex);

		if (this->ArcExtensionDef)
		{
			return this->ArcExtensionDef->Signature;
		}

		return 0;
	}

	void CAddon::Load()
	{
		this->QueueAction(EAddonAction::Load);
	}

	void CAddon::Unload()
	{
		/* Before queuing, so a retry Load cannot land behind this Unload. */
		this->CancelLoadRetry();
		this->QueueAction(EAddonAction::Unload);
	}

	void CAddon::Uninstall()
	{
		this->CancelLoadRetry();
		this->QueueAction(EAddonAction::Uninstall);
	}

	void CAddon::Inspect()
	{
		this->QueueAction(EAddonAction::Inspect);
	}

	void CAddon::Destroy()
	{
		this->CancelLoadRetry();

		{
			const std::lock_guard<std::mutex> lock(this->ActionQueue->Mutex);

			std::queue<EAddonAction> empty;
			std::swap(this->ActionQueue->Actions, empty);
		}

		this->QueueAction(EAddonAction::Destroy);
	}

	bool CAddon::WaitDestroyed(std::chrono::steady_clock::time_point aDeadline)
	{
		const std::shared_ptr<AddonActionQueue_t>& queue = this->ActionQueue;

		std::unique_lock<std::mutex> lock(queue->Mutex);

		if (queue->ConVar.wait_until(lock, aDeadline, [&queue] { return queue->Owner == nullptr && !queue->IsDraining; }))
		{
			return true;
		}

		return !queue->IsDraining;
	}

	void CAddon::CheckUpdate(bool aIsScheduled)
	{
		if (aIsScheduled)
		{
			this->QueueAction(EAddonAction::CheckUpdateScheduled);
			return;
		}

		this->IsUpdateCheckQueued = true;
		this->QueueAction(EAddonAction::CheckUpdate);
	}

	void CAddon::CheckAndUpdate()
	{
		this->IsUpdateCheckQueued = true;
		this->QueueAction(EAddonAction::CheckAndUpdate);
	}

	void CAddon::Update()
	{
		this->QueueAction(EAddonAction::Update);
	}

	void CAddon::RequestUpdate(std::string aUpdateURL)
	{
		{
			const std::lock_guard<std::mutex> lock(this->ActionQueue->Mutex);
			this->RequestedUpdateURL = std::move(aUpdateURL);
		}

		this->QueueAction(EAddonAction::UpdateRequested);
	}

	void CAddon::QueueAction(EAddonAction aAction)
	{
		CAddon::QueueAction(this->ActionQueue, aAction);
	}

	void CAddon::QueueAction(const std::shared_ptr<AddonActionQueue_t>& aQueue, EAddonAction aAction, const Clockwork::CancellationToken* aToken)
	{
		const std::lock_guard<std::mutex> lock(aQueue->Mutex);

		if (!aQueue->Owner) { return; }

		/* Checked under the lock, CancelLoadRetry cancels under it too. */
		if (aToken && aToken->IsCancelled()) { return; }

		aQueue->Actions.push(aAction);

		if (aQueue->IsQueued) { return; }

		aQueue->IsQueued = true;

		aQueue->Dispatcher->Dispatch([aQueue]()
		{
			CAddon::DrainActions(aQueue);
		});
	}

	void CAddon::DrainActions(const std::shared_ptr<AddonActionQueue_t>& aQueue)
	{
		std::unique_lock<std::mutex> lock(aQueue->Mutex);

		/* The destructor drains too, one drainer at a time keeps the actions in order. */
		aQueue->ConVar.wait(lock, [&aQueue] { return !aQueue->IsDraining; });

		aQueue->IsDraining = true;

		while (aQueue->Owner && !aQueue->Actions.empty())
		{
			EAddonAction action = aQueue->Actions.front();
			aQueue->Actions.pop();

			CAddon* owner = aQueue->Owner;

			lock.unlock();
			owner->RunAction(action);
			lock.lock();

			if (action == EAddonAction::Destroy)
			{
				aQueue->Owner = nullptr;

				std::queue<EAddonAction> empty;
				std::swap(aQueue->Actions, empty);
			}
		}

		aQueue->IsDraining = false;
		aQueue->IsQueued = false;
		aQueue->ConVar.notify_all();
	}

	void CAddon::RunAction(EAddonAction aAction)
	{
		this->RunningAction = aAction;
		this->Flags |= EAddonFlags::RunningAction;

		switch (aAction)
		{
			case EAddonAction::Create:
			{
				this->LogTrace("CAddon::Create(): %s", this->Location.string().c_str());
				this->EnumInterfaces();
				this->RestoreArcExtension();
				this->CheckUpdate(/*scheduled=*/true);
				this->NotifyAddonState(EAddonStateNotify::Inspected, this->GetSignature());

				this->UpdateBeforeFirstLoad();

				/* State is still None, so ShouldLoad applies the last load state. */
				this->LoadInternal();
				break;
			}
			case EAddonAction::Destroy:
			{
				this->Flags |= EAddonFlags::Destroying;
				this->CancelLoadRetry();
				this->LogTrace("CAddon::Destroy(): %s", this->Location.string().c_str());
				this->UnloadInternal();
				break;
			}
			case EAddonAction::Inspect:
			{
				this->InspectInternal();
				break;
			}
			case EAddonAction::Load:
			{
				this->LoadInternal();
				break;
			}
			case EAddonAction::Unload:
			{
				this->IsWaitingForArc = false;
				this->CancelLoadRetry();
				this->LoadRetries = 0;
				this->UnloadInternal();
				break;
			}
			case EAddonAction::Uninstall:
			{
				this->IsWaitingForArc = false;
				this->CancelLoadRetry();
				this->LoadRetries = 0;
				this->UninstallInternal();
				break;
			}
			case EAddonAction::CheckUpdate:
			{
				this->CheckUpdateOnDemand();
				this->IsUpdateCheckQueued = false;
				break;
			}
			case EAddonAction::CheckUpdateScheduled:
			{
				this->CheckUpdateInternal(/*scheduled=*/true);
				break;
			}
			case EAddonAction::CheckAndUpdate:
			{
				this->CheckUpdateInternal(/*scheduled=*/false);

				bool isUpdated = false;

				if (this->IsUpdateAvailable())
				{
					isUpdated = this->UpdateInternal();
				}

				this->IsUpdateCheckQueued = false;
				this->NotifyAddonCheckedAndUpdated(this->GetSignature(), isUpdated);
				break;
			}
			case EAddonAction::Update:
			{
				bool isUpdated = this->UpdateInternal();

				/* UpdateInternal already notified, if it takes effect after restarting. */
				if (!this->IsUpdateAvailable() && !(isUpdated && this->IsLoaded() && this->IsStateLocked()))
				{
					this->NotifyAddonUpdateChecked(this->GetName(), isUpdated ? EUpdateCheckResult::Updated : EUpdateCheckResult::UpToDate);
				}
				break;
			}
			case EAddonAction::UpdateRequested:
			{
				this->UpdateRequestedInternal();
				break;
			}
			case EAddonAction::ArcUnloaded:
			{
				if (this->IsArcExtension() && this->IsLoaded())
				{
					this->UnloadInternal();
					this->LoadInternal();
				}
				break;
			}
		}

		this->Flags &= ~EAddonFlags::RunningAction;
		this->RunningAction = EAddonAction::None;
	}

	void CAddon::SetAddonDef(const AddonDefV1_t& aAddonDef)
	{
		if (this->NexusAddonDefV1)
		{
			delete this->NexusAddonDefV1;
		}

		this->NexusAddonDefV1 = new AddonDefV1_t(aAddonDef);

		if (this->NexusAddonDefV1->Provider == EUpdateProvider::None && this->NexusAddonDefV1->UpdateLink)
		{
			this->NexusAddonDefV1->Provider = GetProviderFromUrl(this->NexusAddonDefV1->UpdateLink);

			if (this->NexusAddonDefV1->Provider != EUpdateProvider::None)
			{
				this->LogDebug(
					"Derived update provider %s from update link. (%s)",
					ToString(this->NexusAddonDefV1->Provider),
					this->Location.string().c_str()
				);
			}
		}
	}

	void CAddon::LoadInternal()
	{
		this->LogTrace("CAddon::LoadInternal(%s)", this->Location.string().c_str());

		if (this->IsLoaded())
		{
			this->LogDebug("Cannot load. Already loaded. (%s)", this->Location.string().c_str());
			return;
		}

		if (this->IsStateLocked())
		{
			this->LogDebug("Cannot load. State is locked. (%s)", this->Location.string().c_str());
			return;
		}

		this->ClearLoadError();

		if (!Core::CanRead(this->Location))
		{
			this->State = Engine::EAddonState::NotLoaded;
			this->RetryLoad("File is being written or locked.");
			return;
		}

		Engine::MD5_t md5 = Core::Crypt::MD5FromFile(this->Location);

		if (md5.empty())
		{
			this->State = Engine::EAddonState::NotLoaded;
			this->RetryLoad("File cannot be read.");
			return;
		}

		/* If the file is different than when the interfaces were read, or they could not be read, refresh them. */
		if (md5 != this->GetMD5() || !this->HasReadInterfaces)
		{
			this->EnumInterfaces();
		}

		/* Update MD5. */
		this->MD5 = md5;

		if (!this->HasReadInterfaces)
		{
			this->State = Engine::EAddonState::NotLoaded;
			this->RetryLoad("Addon interfaces cannot be read.");
			return;
		}

		bool isArcExtension = this->IsArcExtension();

		if (!this->HasInterface(EAddonInterfaces::Nexus) && !isArcExtension)
		{
			this->LogDebug("Cannot load. No Nexus addon interface. (%s)", this->Location.string().c_str());

			if (this->ModuleInterfaces == EAddonInterfaces::None)
			{
				this->FailLoad(ELoadError::NoInterface);
			}

			return;
		}

		if (isArcExtension && !this->ShouldLoadArcExtension()) { return; }

		HMODULE module = LoadLibraryA(this->Location.string().c_str());

		if (!module)
		{
			DWORD lasterror = GetLastError();
			const std::error_condition ecnd = std::system_category().default_error_condition(lasterror);
			this->LogWarning(
				"Cannot load. LoadLibrary(%s) failed: %s (%d)",
				this->Location.string().c_str(),
				ecnd.message().c_str(),
				lasterror
			);
			if (IsTransientLoadError(lasterror))
			{
				this->State = Engine::EAddonState::NotLoaded;
				this->RetryLoad("Module is blocked.");
			}
			else
			{
				this->FailLoad(ELoadError::LibraryFailed);
			}

			return;
		}

		if (isArcExtension)
		{
			this->LoadArcExtension(module);
			return;
		}

		GETADDONDEF_V1 getAddonDef = nullptr;

		if (!Core::Windows::FindFunction(module, &getAddonDef, "GetAddonDef"))
		{
			this->LogDebug("Cannot load. Interface was set, but is not actually present. (%s)", this->Location.string().c_str());
			this->ModuleInterfaces &= ~EAddonInterfaces::Nexus;
			FreeLibrary(module);

			if (this->ModuleInterfaces == EAddonInterfaces::None)
			{
				this->FailLoad(ELoadError::NoInterface);
			}
			else
			{
				this->State = Engine::EAddonState::NotLoaded;
			}

			return;
		}

		AddonDefV1_t* addondef = nullptr;
		Core::Windows::Fault_t fault{};
		if (!Core::Windows::Guard([&] { addondef = getAddonDef(); }, &fault))
		{
			this->LogCritical("GetAddonDef callback of %s crashed. %s", Engine::Diagnostics::GetModuleName(getAddonDef).c_str(), Core::Windows::ToString(fault).c_str());
		}

		if (addondef == nullptr)
		{
			this->LogWarning("Cannot load. Addon definition was nullptr. (%s)", this->Location.string().c_str());
			FreeLibrary(module);
			this->FailLoad(ELoadError::MissingRequirements);
			return;
		}

		this->SetAddonDef(*addondef);

		if (!addondef->HasMinimumRequirements())
		{
			this->LogWarning("Cannot load. Addon definition does not fulfill minimum requirements. (%s)", this->Location.string().c_str());
			FreeLibrary(module);
			this->FailLoad(ELoadError::MissingRequirements);
			return;
		}

		if (!this->Config)
		{
			this->Config = this->ConfigMgr->RegisterConfig(this->NexusAddonDefV1->Signature);
		}

		assert(this->Config);

		if (this->IsDuplicate())
		{
			this->LogWarning("Canceled load. Addon is a duplicate. (%s)", this->Location.string().c_str());
			FreeLibrary(module);
			this->FailLoad(ELoadError::Duplicate);
			return;
		}

		if (!this->ShouldLoad())
		{
			/* Should load prints debug reasons, no need to also print here. */
			FreeLibrary(module);
			this->State = Engine::EAddonState::NotLoaded;
			return;
		}

		AddonAPI_t* api = GW2::API::Get(this->NexusAddonDefV1->APIVersion);

		if (api == nullptr && this->NexusAddonDefV1->APIVersion > 0)
		{
			this->LogWarning(
				"Canceled load. Addon requested an API revision that doesn't exist (%u). (%s)",
				this->NexusAddonDefV1->APIVersion,
				this->Location.string().c_str()
			);
			FreeLibrary(module);
			this->FailLoad(ELoadError::WrongAPI);
			return;
		}

		if ((this->NexusAddonDefV1->Flags & EAddonDefFlags::DisableHotloading) == EAddonDefFlags::DisableHotloading
			|| this->NexusAddonDefV1->Unload == nullptr)
		{
			this->Flags |= EAddonFlags::StateLocked;
			this->Flags |= EAddonFlags::FileLocked;
		}

		this->Module = module;

		MODULEINFO moduleInfo{};
		GetModuleInformation(GetCurrentProcess(), this->Module, &moduleInfo, sizeof(moduleInfo));
		this->ModuleSize = moduleInfo.SizeOfImage;

		bool isLoaded = false;

		auto start_time = std::chrono::high_resolution_clock::now();
		{
			PROFILE_SCOPE("Load/" + Raidcore::Engine::Diagnostics::GetModuleName(this->NexusAddonDefV1->Load));
			Core::Windows::Fault_t fault{};
			isLoaded = Core::Windows::Guard([&] { this->NexusAddonDefV1->Load(api); }, &fault);

			if (!isLoaded)
			{
				this->LogCritical("Load callback of %s crashed. %s", Engine::Diagnostics::GetModuleName(this->NexusAddonDefV1->Load).c_str(), Core::Windows::ToString(fault).c_str());
			}
		}
		auto end_time = std::chrono::high_resolution_clock::now();
		auto time = end_time - start_time;

		if (!isLoaded)
		{
			std::string refcleanup = Engine::CRefCleanerContext::Get()->CleanupRefs(this->Module, (PBYTE)this->Module + this->ModuleSize);

			if (!refcleanup.empty())
			{
				this->LogWarning("(%s) %s", this->Location.string().c_str(), refcleanup.c_str());
			}

			/* Not freed: threads or hooks it started before crashing may still run its code. */
			this->Module = nullptr;
			this->ModuleSize = 0;
			this->State = Engine::EAddonState::NotLoaded;
			return;
		}

		this->NotifyAddonState(EAddonStateNotify::Loaded, this->NexusAddonDefV1->Signature);
		this->EventApi->Raise(EV_ADDON_LOADED, &this->NexusAddonDefV1->Signature);
		this->EventApi->Raise(this->NexusAddonDefV1->Signature, GW2::EV_MUMBLE_IDENTITY_UPDATED, static_cast<void*>(this->MumbleReader->GetLegacyIdentity()));
		this->EventApi->Raise(this->NexusAddonDefV1->Signature, GW2::EV_MUMBLE_IDENTITY_UPDATED_V2, static_cast<void*>(this->MumbleReader->GetIdentity()));

		this->Config->LastGameBuild = this->BuildInfo->GetGameBuild();
		this->Config->LastName = this->NexusAddonDefV1->GetName();

		/* A block left from an older version would hide the next volatile block. */
		this->Config->DisableVersion.clear();
		this->State = Engine::EAddonState::Loaded;
		this->LoadRetries = 0;
		this->ConfigMgr->SaveConfigs();

		this->LogInfo(
			"Loaded addon: %s\n"
			"\tSignature: 0x%08X\n"
			"\tAddress Space: %p - %p\n"
			"\tAPI Version: %d\n"
			"\tFlags: %u\n"
			"\tDefFlags: %u\n"
			"\tTook %u microseconds to load.",
			this->Location.string().c_str(),
			this->NexusAddonDefV1->Signature,
			this->Module,
			((PBYTE)this->Module) + this->ModuleSize,
			this->NexusAddonDefV1->APIVersion,
			this->Flags,
			this->NexusAddonDefV1->Flags,
			time / std::chrono::microseconds(1)
		);
	}

	void CAddon::FailLoad(ELoadError aReason)
	{
		this->LoadError = aReason;
		this->State = Engine::EAddonState::LoadError;
	}

	void CAddon::ClearLoadError()
	{
		if (this->State != Engine::EAddonState::LoadError) { return; }

		this->LoadError = ELoadError::None;
		this->State = Engine::EAddonState::NotLoaded;
	}

	void CAddon::UnloadInternal()
	{
		this->LogTrace("CAddon::UnloadInternal(%s)", this->Location.string().c_str());

		if (!this->IsLoaded())
		{
			this->LogDebug("Already unloaded. (%s)", this->Location.string().c_str());
			return;
		}

		if (this->IsStateLocked() && !this->IsDestroying())
		{
			this->LogDebug("Cannot unload. State is locked. (%s)", this->Location.string().c_str());
			return;
		}

		if (this->IsArcExtension())
		{
			this->UnloadArcExtension();
			return;
		}

		std::string strUnloadInfo;
		bool        isUnloaded = true;

		if (this->NexusAddonDefV1->Unload)
		{
			auto start_time = std::chrono::high_resolution_clock::now();
			{
				PROFILE_SCOPE("Unload/" + Raidcore::Engine::Diagnostics::GetModuleName(this->NexusAddonDefV1->Unload));
				Core::Windows::Fault_t fault{};
				isUnloaded = Core::Windows::Guard([&] { this->NexusAddonDefV1->Unload(); }, &fault);

				if (!isUnloaded)
				{
					this->LogCritical("Unload callback of %s crashed. %s", Engine::Diagnostics::GetModuleName(this->NexusAddonDefV1->Unload).c_str(), Core::Windows::ToString(fault).c_str());
				}
			}
			auto end_time = std::chrono::high_resolution_clock::now();
			auto time = end_time - start_time;

			if (isUnloaded)
			{
				strUnloadInfo = std::format("Took {} microseconds to unload.", time / std::chrono::microseconds(1));
			}
			else
			{
				strUnloadInfo = "Unload crashed, the module stays mapped.";
			}
		}
		else
		{
			strUnloadInfo = "No unload routine defined.";
		}

		std::string refcleanup = Engine::CRefCleanerContext::Get()->CleanupRefs(this->Module, (PBYTE)this->Module + this->ModuleSize);

		if (!refcleanup.empty())
		{
			this->LogWarning("(%s) %s", this->Location.string().c_str(), refcleanup.c_str());
		}

		if ((this->Flags & EAddonFlags::Destroying) != EAddonFlags::Destroying)
		{
			this->NotifyAddonState(EAddonStateNotify::Unloaded, this->NexusAddonDefV1->Signature);
			this->EventApi->Raise(EV_ADDON_UNLOADED, &this->NexusAddonDefV1->Signature);
		}

		/* A state-locked addon is only unloaded on shutdown, so it can save its settings; its module stays mapped,
		 * as it may still have threads running. So does one that crashed while unloading. */
		if (!this->IsStateLocked() && isUnloaded)
		{
			FreeLibrary(this->Module);
		}

		this->Module = nullptr;
		this->ModuleSize = 0;

		this->State = Engine::EAddonState::NotLoaded;

		this->LogInfo(
			"Unloaded addon: %s\n\tSignature: 0x%08X\n\tFlags: %u\n\t%s",
			this->Location.string().c_str(),
			this->NexusAddonDefV1->Signature,
			this->Flags,
			strUnloadInfo.c_str()
		);
	}

	std::string CAddon::GetName()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->GetName();
		}

		{
			const std::lock_guard<std::mutex> lock(this->ArcExtensionMutex);

			if (this->ArcExtensionDef && !this->ArcExtensionDef->Name.empty())
			{
				return this->ArcExtensionDef->Name;
			}
		}

		if (!this->Location.empty())
		{
			return this->Location.filename().string();
		}

		return "";
	}

	std::string CAddon::GetAuthor()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->GetAuthor();
		}

		return "";
	}

	std::string CAddon::GetDescription()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->GetDescription();
		}

		return "";
	}

	std::string CAddon::GetVersion()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->Version.string();
		}

		const std::lock_guard<std::mutex> lock(this->ArcExtensionMutex);

		if (this->ArcExtensionDef)
		{
			return this->ArcExtensionDef->Build;
		}

		return "";
	}

	uint32_t CAddon::GetAPIVersion()
	{
		if (this->NexusAddonDefV1)
		{
			return this->NexusAddonDefV1->APIVersion;
		}

		return 0;
	}

	Config_t* CAddon::GetConfig()
	{
		return this->Config;
	}

	bool CAddon::HasInterface(EAddonInterfaces aInterface) const
	{
		return (bool)(this->ModuleInterfaces & aInterface);
	}

	bool CAddon::IsDuplicate()
	{
		return this->Loader->IsTrackedSafe(this->GetSignature(), this->GetBase());
	}

	bool CAddon::IsRunningAction() const
	{
		return (this->Flags & EAddonFlags::RunningAction) == EAddonFlags::RunningAction;
	}

	bool CAddon::IsDestroying() const
	{
		return (this->Flags & EAddonFlags::Destroying) == EAddonFlags::Destroying;
	}

	EAddonAction CAddon::GetRunningAction() const
	{
		return this->RunningAction;
	}

	bool CAddon::IsFileLocked() const
	{
		return (this->Flags & EAddonFlags::FileLocked) == EAddonFlags::FileLocked;
	}

	bool CAddon::IsStateLocked() const
	{
		return (this->Flags & EAddonFlags::StateLocked) == EAddonFlags::StateLocked;
	}

	bool CAddon::IsMissingRequirements() const
	{
		return this->LoadError == ELoadError::MissingRequirements;
	}

	ELoadError CAddon::GetLoadError() const
	{
		return this->LoadError;
	}

	bool CAddon::IsUninstalled() const
	{
		return (this->Flags & EAddonFlags::Uninstalled) == EAddonFlags::Uninstalled;
	}

	bool CAddon::IsUpdateAvailable() const
	{
		return (this->Flags & EAddonFlags::UpdateAvailable) == EAddonFlags::UpdateAvailable;
	}

	bool CAddon::IsCheckingForUpdates() const
	{
		EAddonAction running = this->RunningAction;

		return this->IsUpdateCheckQueued
			|| running == EAddonAction::CheckUpdate
			|| running == EAddonAction::CheckUpdateScheduled
			|| running == EAddonAction::CheckAndUpdate
			|| running == EAddonAction::UpdateRequested;
	}

	bool CAddon::IsVersionDisabled() const
	{
		if (!this->Config) { return false; }

		/* Tiny optimization, to not calculate the entire MD5. */
		if (this->Config->DisableVersion.empty())
		{
			return false;
		}

		return this->Config->DisableVersion == this->GetMD5().string();
	}

	bool CAddon::SupportsLoading() const
	{
		return this->HasInterface(EAddonInterfaces::Nexus) || this->IsArcExtension();
	}

	bool CAddon::SupportsUpdates() const
	{
		return this->HasInterface(EAddonInterfaces::Nexus) || this->IsArcExtension();
	}

	void CAddon::OnArcStateNotify(ArcDPS::EArcStateNotify aState)
	{
		switch (aState)
		{
			case ArcDPS::EArcStateNotify::Ready:
			{
				if (this->IsWaitingForArc.exchange(false))
				{
					this->QueueAction(EAddonAction::Load);
				}
				break;
			}
			case ArcDPS::EArcStateNotify::Unloaded:
			{
				/* Judged by the action, a load may still be running. */
				this->QueueAction(EAddonAction::ArcUnloaded);
				break;
			}
		}
	}

	bool CAddon::IsArcExtension() const
	{
		return this->HasInterface(EAddonInterfaces::ArcDPS) && !this->HasInterface(EAddonInterfaces::Nexus);
	}

	void CAddon::RestoreArcExtension()
	{
		if (!this->IsArcExtension()) { return; }

		uint32_t signature = 0;
		Config_t* config = this->ConfigMgr->FindByFileName(GetFileNameUTF8(this->Location), signature);

		if (!config) { return; }

		this->Config = config;

		const std::lock_guard<std::mutex> lock(this->ArcExtensionMutex);
		this->ArcExtensionDef = ArcDPS::ExtensionDef_t{ .Signature = signature, .Name = config->LastName };
	}

	bool CAddon::ShouldLoadArcExtension()
	{
		/* Set before the check, ArcDPS may become ready in between. The state is kept, so the last load state still applies. */
		this->IsWaitingForArc = true;

		if (!this->ArcApi->IsReady())
		{
			this->LogInfo("Cannot load yet. Waiting for ArcDPS. (%s)", this->Location.string().c_str());
			return false;
		}

		this->IsWaitingForArc = false;

		/* A file that was never loaded has to load to tell its signature. */
		if (!this->Config || this->ShouldLoad()) { return true; }

		/* ArcDPS may have loaded it by itself, LoadArcExtension removes it again. */
		HMODULE module = nullptr;

		if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, this->Location.c_str(), &module)
			&& std::ranges::contains(this->ArcApi->GetExtensions(), module, &ArcDPS::ExtensionDef_t::Module))
		{
			return true;
		}

		this->State = Engine::EAddonState::NotLoaded;
		return false;
	}

	void CAddon::LoadArcExtension(HMODULE aModule)
	{
		ArcDPS::ExtensionDef_t extension{};
		ArcDPS::EAddExtResult result = this->ArcApi->AddExtension(aModule, extension);

		if (extension.Signature == 0)
		{
			FreeLibrary(aModule);

			switch (result)
			{
				case ArcDPS::EAddExtResult::NotInitialized:
				{
					this->IsWaitingForArc = true;
					return;
				}
				case ArcDPS::EAddExtResult::Duplicate:         { this->FailLoad(ELoadError::Duplicate);           break; }
				case ArcDPS::EAddExtResult::LoadLibraryFailed: { this->FailLoad(ELoadError::LibraryFailed);       break; }
				case ArcDPS::EAddExtResult::NoSlotsLeft:
				case ArcDPS::EAddExtResult::Shutdown:          { this->State = Engine::EAddonState::NotLoaded;    break; }
				default:                                       { this->FailLoad(ELoadError::MissingRequirements); break; }
			}

			this->LogWarning("Cannot load. ArcDPS did not accept the extension. Result: %d (%s)", static_cast<int32_t>(result), this->Location.string().c_str());
			return;
		}

		{
			const std::lock_guard<std::mutex> lock(this->ArcExtensionMutex);
			this->ArcExtensionDef = extension;
		}

		this->Config = this->ConfigMgr->RegisterConfig(extension.Signature);
		this->ConfigMgr->SetFileName(extension.Signature, GetFileNameUTF8(this->Location));
		this->Config->LastName = extension.Name;

		if (!this->ShouldLoad())
		{
			if (this->RemoveArcExtension(aModule))
			{
				this->State = Engine::EAddonState::NotLoaded;
				this->ConfigMgr->SaveConfigs();
				return;
			}
		}
		else
		{
			this->Config->DisableVersion.clear();
		}

		this->Module = aModule;

		MODULEINFO moduleInfo{};
		GetModuleInformation(GetCurrentProcess(), this->Module, &moduleInfo, sizeof(moduleInfo));
		this->ModuleSize = moduleInfo.SizeOfImage;

		this->Config->LastGameBuild = this->BuildInfo->GetGameBuild();
		this->State = Engine::EAddonState::Loaded;
		this->LoadRetries = 0;
		this->ConfigMgr->SaveConfigs();

		this->NotifyAddonState(EAddonStateNotify::Loaded, extension.Signature);

		if (result == ArcDPS::EAddExtResult::ImGuiVersionMismatch)
		{
			this->LogWarning("ArcDPS disabled the UI of the extension, it is built for a different ImGui version. (%s)", this->Location.string().c_str());
		}

		this->LogInfo(
			"Loaded ArcDPS extension: %s\n"
			"\tSignature: 0x%08X\n"
			"\tAddress Space: %p - %p\n"
			"\tBuild: %s",
			this->Location.string().c_str(),
			extension.Signature,
			this->Module,
			((PBYTE)this->Module) + this->ModuleSize,
			extension.Build.c_str()
		);
	}

	void CAddon::UnloadArcExtension()
	{
		uint32_t signature = this->GetSignature();

		/* Still loaded while destroying means shutdown: ArcDPS releases its extensions itself and may already be doing so.
		 * The module stays mapped. */
		if (!this->IsDestroying())
		{
			if (!this->RemoveArcExtension(this->Module)) { return; }

			this->NotifyAddonState(EAddonStateNotify::Unloaded, signature);
		}

		this->Module = nullptr;
		this->ModuleSize = 0;
		this->State = Engine::EAddonState::NotLoaded;

		this->LogInfo("Unloaded ArcDPS extension: %s\n\tSignature: 0x%08X", this->Location.string().c_str(), signature);
	}

	bool CAddon::RemoveArcExtension(HMODULE aModule)
	{
		if (!this->ArcApi->RemoveExtension(this->GetSignature()))
		{
			this->Flags |= EAddonFlags::StateLocked;
			this->Flags |= EAddonFlags::FileLocked;
			this->LogWarning("Cannot unload. The extension does not support it. (%s)", this->Location.string().c_str());
			return false;
		}

		std::this_thread::sleep_for(ARC_CALLBACK_GRACE);
		FreeLibrary(aModule);

		/* While it stays mapped, loading the path returns the old module even if the file was replaced. */
		HMODULE mapped = nullptr;

		if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, this->Location.c_str(), &mapped))
		{
			this->Flags |= EAddonFlags::FileLocked;
			this->LogDebug("Module is still mapped after removing the extension. (%s)", this->Location.string().c_str());
		}

		return true;
	}

	void CAddon::InspectInternal()
	{
		Engine::MD5_t md5 = Core::Crypt::MD5FromFile(this->Location);

		if (this->IsLoaded())
		{
			/* A scan during the update before the first load saw the new file before LoadInternal stored its MD5. */
			if (md5 == this->GetMD5()) { return; }

			this->LogDebug("File changed while loaded. Reloading. (%s)", this->Location.string().c_str());
			this->CancelLoadRetry();
			this->LoadRetries = 0;

			bool wasLocked = this->IsStateLocked();
			this->UnloadInternal();

			/* An ArcDPS extension only tells that it cannot unload when it is asked to. */
			if (this->IsLoaded() && !wasLocked && this->IsStateLocked())
			{
				this->NotifyAddonUpdatedRestart(this->GetName());
			}

			this->LoadInternal();
			return;
		}

		/* Unreadable again: the next scan sees the change and inspects it again. Equal: already inspected. */
		if (md5.empty() || (md5 == this->GetMD5() && this->HasReadInterfaces)) { return; }

		this->LogDebug("File changed while unloaded. Inspecting. (%s)", this->Location.string().c_str());

		this->MD5 = md5;
		this->EnumInterfaces();
		this->ClearLoadError();
		this->NotifyAddonState(EAddonStateNotify::Inspected, this->GetSignature());

		/* No config yet means it never got that far, a new config loads by default. */
		if (!this->Config || this->Config->LastLoadState)
		{
			this->LoadInternal();
		}
	}

	void CAddon::UninstallInternal()
	{
		this->LogTrace("CAddon::UninstallInternal(%s)", this->Location.string().c_str());

		if (this->IsUninstalled())
		{
			this->LogDebug("Already uninstalled. (%s)", this->Location.string().c_str());
			return;
		}

		/* If still loaded but state isn't locked, unload first. */
		if (this->IsLoaded() && !this->IsStateLocked())
		{
			this->LogDebug("Still loaded but state isn't locked requeing with unload. (%s)", this->Location.string().c_str());

			/* Queue unload. */
			this->Unload();

			/* Queue uninstall. */
			this->Uninstall();

			/* Cancel this uninstall procedure. */
			return;
		}

		/* Set the flag. */
		this->Flags |= EAddonFlags::Uninstalled;

		/* If it's statelocked and still loaded, keep the config in memory, but remove from disk. */
		if (this->IsLoaded() && this->IsStateLocked())
		{
			this->LogDebug(
				"Addon is still loaded, config already removed: %s",
				this->Location.string().c_str()
			);

			if (this->Config)
			{
				this->Config->Persist = false;

				/* Already remove the config from disk. */
				this->ConfigMgr->SaveConfigs();
			}
		}
		else if (!this->IsLoaded())
		{
			this->ConfigMgr->DeleteConfig(this->GetSignature());
		}
		else
		{
			/* If we reach this, the addon is still loaded, but not state locked. However it should've been unloaded first based on this exact check prior.*/
			assert(false && "Unreachable code.");
		}

		if (this->IsFileLocked())
		{
			this->LogWarning(
				"Addon is still loaded, it will be uninstalled the next time the game is started: %s",
				this->Location.string().c_str()
			);

			/* File is locked, try to move it into temp so it can be deleted next game start. */
			try
			{
				std::filesystem::path targetLocation = Core::GetUnusedPath(this->TempDirectory / this->Location.filename().string().append(".uninstall"));
				std::filesystem::rename(this->Location, targetLocation);

				this->LogDebug(
					"Addon uninstall.\n\tOld Location: %s\n\tNew Location: %s",
					this->Location.string().c_str(),
					targetLocation.string().c_str()
				);

				this->Location = targetLocation;
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				this->Flags |= EAddonFlags::FileLocked;
				this->LogCritical(
					"Error while trying to uninstall(move) locked addon: %s (%s)",
					fErr.what(),
					this->Location.string().c_str()
				);
			}
		}
		else
		{
			/* File is not locked, we try to remove it. */
			try
			{
				this->LogInfo("Uninstalled addon: %s", this->Location.string().c_str());
				std::filesystem::remove(this->Location);
				this->Location.clear();
				this->MD5.clear();
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				this->Flags |= EAddonFlags::FileLocked;
				this->LogWarning(
					"Cannot remove addon from disk: %s (%s)",
					fErr.what(),
					this->Location.string().c_str()
				);
			}
		}

		this->Loader->NotifyChanges();
	}

	const EAddonInterfaces& CAddon::EnumInterfaces()
	{
		this->LogTrace("CAddon::EnumInterfaces(%s)", this->Location.string().c_str());

		/* Reset interfaces. */
		this->ModuleInterfaces = EAddonInterfaces::None;
		this->HasReadInterfaces = true;

		if (this->Location.empty()) { return this->ModuleInterfaces; }

		const Core::Windows::Exports_t exports = Core::Windows::ReadExports(this->Location);

		/* Unreadable or not a complete DLL yet. A file that stays invalid runs out of load retries. */
		if (exports.Architecture == Core::Windows::EArchitecture::None)
		{
			this->LogWarning("Cannot enumerate addon interfaces. Not a readable DLL. (%s)", this->Location.string().c_str());
			this->HasReadInterfaces = false;
			return this->ModuleInterfaces;
		}

		if (exports.Architecture != Core::Windows::ARCH_CURRENT)
		{
			this->LogWarning("Cannot enumerate addon interfaces. DLL is built for a different architecture. (%s)", this->Location.string().c_str());
			return this->ModuleInterfaces;
		}

		EAddonInterfaces interfaces = EAddonInterfaces::None;

		/* Only Nexus addons are loaded here, the definition cannot be read without running the module. */
		bool isTransient = false;

		if (exports.Has("GetAddonDef") && this->ReadAddonDef(isTransient))
		{
			interfaces |= EAddonInterfaces::Nexus;
		}

		if (isTransient)
		{
			this->HasReadInterfaces = false;
		}

		if (exports.Has("get_init_addr") &&
			exports.Has("get_release_addr"))
		{
			interfaces |= EAddonInterfaces::ArcDPS;
		}

		if (exports.Has("gw2addon_get_description") &&
			exports.Has("gw2addon_load") &&
			exports.Has("gw2addon_unload"))
		{
			interfaces |= EAddonInterfaces::UOAOM;
		}

		if (exports.Has("D3D11CreateDevice") &&
			exports.Has("D3D11CreateDeviceAndSwapChain"))
		{
			if (!(exports.Has("D3D11CoreCreateDevice") &&
				exports.Has("D3D11CoreCreateLayeredDevice") &&
				exports.Has("D3D11CoreGetLayeredDeviceSize") &&
				exports.Has("D3D11CoreRegisterLayers")))
			{
				this->LogDebug("Stub D3D11. (%s)", this->Location.string().c_str());
			}

			interfaces |= EAddonInterfaces::D3D11Proxy;
		}

		if (exports.Has("CreateDXGIFactory") &&
			exports.Has("CreateDXGIFactory1") &&
			exports.Has("CreateDXGIFactory2"))
		{
			if (!(exports.Has("DXGIGetDebugInterface1") &&
				exports.Has("CompatValue") &&
				exports.Has("CompatString")))
			{
				this->LogDebug("Stub DXGI. (%s)", this->Location.string().c_str());
			}

			interfaces |= EAddonInterfaces::DXGIProxy;
		}

		this->ModuleInterfaces = interfaces;

		this->LogDebug("Interfaces: %u (%s)", this->ModuleInterfaces, this->Location.string().c_str());

		return this->ModuleInterfaces;
	}

	bool CAddon::ReadAddonDef(bool& aIsTransient)
	{
		aIsTransient = false;

		HMODULE module = LoadLibraryA(this->Location.string().c_str());

		if (!module)
		{
			DWORD lasterror = GetLastError();
			aIsTransient = IsTransientLoadError(lasterror);
			const std::error_condition ecnd = std::system_category().default_error_condition(lasterror);
			this->LogWarning(
				"Cannot read addon definition. LoadLibrary(%s) failed: %s (%d)",
				this->Location.string().c_str(),
				ecnd.message().c_str(),
				lasterror
			);
			return false;
		}

		GETADDONDEF_V1 getAddonDef = nullptr;

		bool found = Core::Windows::FindFunction(module, &getAddonDef, "GetAddonDef");

		if (found)
		{
			AddonDefV1_t* addondef = nullptr;
			Core::Windows::Fault_t fault{};
			if (!Core::Windows::Guard([&] { addondef = getAddonDef(); }, &fault))
			{
				this->LogCritical("GetAddonDef callback of %s crashed. %s", Engine::Diagnostics::GetModuleName(getAddonDef).c_str(), Core::Windows::ToString(fault).c_str());
			}

			if (addondef)
			{
				this->SetAddonDef(*addondef);
			}
		}

		if (!FreeLibrary(module))
		{
			DWORD lasterror = GetLastError();
			const std::error_condition ecnd = std::system_category().default_error_condition(lasterror);
			this->LogWarning(
				"Cannot free library after reading addon definition. FreeLibrary(%s) failed: %s (%d)",
				this->Location.string().c_str(),
				ecnd.message().c_str(),
				lasterror
			);
		}

		/* The module can pin itself. While it stays mapped, loading the path returns the old module even if the file was replaced. */
		HMODULE mapped = nullptr;

		if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, this->Location.c_str(), &mapped))
		{
			this->Flags |= EAddonFlags::FileLocked;
			this->LogDebug("Module is still mapped after reading the addon definition. (%s)", this->Location.string().c_str());
		}

		return found;
	}

	void CAddon::RetryLoad(const char* aReason)
	{
		if (this->LoadRetries >= ADDON_LOAD_RETRY_ATTEMPTS)
		{
			this->LogWarning("Cannot load. %s Gave up after %u attempts. (%s)", aReason, this->LoadRetries, this->Location.string().c_str());
			this->LoadRetries = 0;
			return;
		}

		std::chrono::seconds delay = ADDON_LOAD_RETRY_DELAY * (1u << this->LoadRetries++);

		this->LogInfo("Cannot load yet. %s Retrying in %llds. (%s)", aReason, delay.count(), this->Location.string().c_str());

		const std::lock_guard<std::mutex> lock(this->ActionQueue->Mutex);

		if (this->LoadRetrySchedule)
		{
			this->LoadRetrySchedule->Cancel();
		}

		this->LoadRetrySchedule = Clockwork::Delay(delay, [queue = this->ActionQueue](Clockwork::CancellationToken aToken)
		{
			CAddon::QueueAction(queue, EAddonAction::Load, &aToken);
		});
	}

	void CAddon::CancelLoadRetry()
	{
		const std::lock_guard<std::mutex> lock(this->ActionQueue->Mutex);

		if (this->LoadRetrySchedule)
		{
			this->LoadRetrySchedule->Cancel();
			this->LoadRetrySchedule = nullptr;
		}
	}

	bool CAddon::ShouldLoad()
	{
		assert(this->Config);

		bool result = true;

		/* Check the last state as per user prefs. But also make sure no state set yet -> Autoload. */
		if (!this->Config->LastLoadState && this->State == Engine::EAddonState::None)
		{
			this->LogDebug("Canceled load. Config->LastLoadState: false. (%s)", this->Location.string().c_str());
			result = false;
		}

		/* If first launch only. */
		if (this->NexusAddonDefV1 && (this->NexusAddonDefV1->Flags & EAddonDefFlags::LaunchOnly) == EAddonDefFlags::LaunchOnly)
		{
			/* First launch means, state wasn't set yet. */
			if (this->State != Engine::EAddonState::None)
			{
				this->Flags |= EAddonFlags::StateLocked;
				this->LogDebug("Canceled load. Only load on initial load. (%s)", this->Location.string().c_str());

				if (this->Config->LastLoadState)
				{
					this->NotifyAddonLoadAfterRestart(this->GetName());
				}

				result = false;
			}
		}

		/* If this version is broken and was disabled. */
		if (this->IsVersionDisabled())
		{
			this->LogDebug("Canceled load. This version is disabled. (%s)", this->Location.string().c_str());
			result = false;
		}

		/* If this addon is volatile and the change difference is greater than 350. */
		if (this->IsVolatileDisabled())
		{
			this->LogDebug(
				"Canceled load. Volatile addon and gamebuild diff is %u. (%s)",
				this->BuildInfo->GetGameBuild() - this->Config->LastGameBuild,
				this->Location.string().c_str()
			);
			this->Config->DisableVersion = this->GetMD5().string();
			this->ConfigMgr->SaveConfigs();

			this->NotifyAddonState(EAddonStateNotify::VolatileDisabled, this->NexusAddonDefV1->Signature);
			this->EventApi->Raise(EV_VOLATILE_ADDON_DISABLED, &this->NexusAddonDefV1->Signature);

			if (this->Config->LastLoadState)
			{
				this->NotifyAddonVolatileDisabled(this->GetName());
			}

			result = false;
		}

		return result;
	}

	bool CAddon::ShouldUpdate()
	{
		assert(this->Config);

		switch (this->Config->UpdateMode)
		{
			default:
			case EUpdateMode::None:       { return false; }
			case EUpdateMode::Background: { return false; }
			case EUpdateMode::Notify:     { return false; }
			case EUpdateMode::Automatic:  { return true; }
		}
	}

	bool CAddon::IsVolatileDisabled() const
	{
		if (!this->NexusAddonDefV1 || !this->Config)
		{
			return false;
		}

		if ((this->NexusAddonDefV1->Flags & EAddonDefFlags::IsVolatile) != EAddonDefFlags::IsVolatile)
		{
			return false;
		}

		/* Already blocked: IsVersionDisabled holds it until the file changes, an update releases it. */
		if (!this->Config->DisableVersion.empty())
		{
			return false;
		}

		return this->Config->LastGameBuild != 0 && this->BuildInfo->GetGameBuild() - this->Config->LastGameBuild > 350;
	}

	bool CAddon::SupportsPreReleases() const
	{
		if (this->NexusAddonDefV1)
		{
			switch (this->NexusAddonDefV1->Provider)
			{
				case EUpdateProvider::GitHub:
				{
					return true;
				}
			}
		}

		return false;
	}

	std::string CAddon::GetProjectPageURL() const
	{
		if (this->NexusAddonDefV1)
		{
			switch (this->NexusAddonDefV1->Provider)
			{
				case EUpdateProvider::GitHub:
				{
					return this->NexusAddonDefV1->UpdateLink;
				}
			}
		}

		return "";
	}

	bool CAddon::CheckUpdateInternal(bool aIsScheduled)
	{
		this->LogTrace("CAddon::CheckUpdateInternal(%s, %s)", aIsScheduled ? "scheduled" : "manual", this->Location.string().c_str());

		if (this->IsUpdateAvailable())
		{
			/* Already checked. */
			return true;
		}

		long long now = Core::Time::GetTimestamp();

		/* Automatic internal checks. */
		if (aIsScheduled)
		{
			/// Scheduled checks only run, when 
			/// - the last scheduled check was 30 minutes ago
			/// - this version is disabled and the last check was over 5 minutes ago

			bool doCheck = false;

			int64_t deltaT = now - this->LastCheckedTimestamp;
			assert(deltaT >= 0);

			if (deltaT >= SCHEDULED_UPDATE_TIMEOUT)
			{
				this->LogTrace(
					"Scheduled update check: DeltaT > %us. (%s)",
					SCHEDULED_UPDATE_TIMEOUT,
					this->Location.string().c_str()
				);
				doCheck = true;
			}
			else if (this->IsVersionDisabled() && (deltaT >= SCHEDULED_UPDATE_TIMEOUT_VERSIONDISABLED))
			{
				this->LogTrace(
					"Scheduled update check: Version disabled. DeltaT > %us. (%s)",
					SCHEDULED_UPDATE_TIMEOUT_VERSIONDISABLED,
					this->Location.string().c_str()
				);
				doCheck = true;
			}

			if (!doCheck)
			{
				return false;
			}
		}

		bool isArcExtension = this->IsArcExtension();

		/* No config: refused for its definition, or an extension that was never loaded. */
		if (!this->Config || (isArcExtension ? this->GetSignature() == 0 : !this->NexusAddonDefV1))
		{
			if (!aIsScheduled)
			{
				this->LogWarning("Canceled update check. The addon is not identified. (%s)", this->Location.string().c_str());
			}

			return false;
		}

		this->UpdateRemoteSHA256.clear();
		this->UpdateRemoteSize = 0;
		this->UpdateRemoteDate = 0;

		bool isChecked = false;

		/* The library is the source of truth for listed addons, the provider and update link are the fallback. */
		if (isArcExtension)
		{
			isChecked = this->CheckArcExtensionUpdate();
		}
		else if (this->NexusAddonDefV1->Provider != EUpdateProvider::Self && this->CheckUpdateViaLibrary())
		{
			isChecked = true;
		}
		else
		{
			switch (this->NexusAddonDefV1->Provider)
			{
				case EUpdateProvider::Raidcore:
				{
					this->LogWarning("Using unimplemented provider. (%s)", this->Location.string().c_str());
					break;
				}
				case EUpdateProvider::GitHub:
				{
					isChecked = this->CheckUpdateViaGitHub();
					break;
				}
				case EUpdateProvider::Direct:
				{
					isChecked = this->CheckUpdateViaDirect(this->NexusAddonDefV1->GetUpdateLink());
					break;
				}
				case EUpdateProvider::Self:
				{
					this->LogTrace("Canceled update check. Provider is self. (%s)", this->Location.string().c_str());
					isChecked = true;
					break;
				}
			}
		}

		this->LastCheckedTimestamp = now;

		/* On-demand checks apply their result themselves. */
		if (aIsScheduled)
		{
			this->OnUpdateChecked();
		}

		return isChecked;
	}

	void CAddon::CheckUpdateOnDemand()
	{
		if (!this->CheckUpdateInternal(/*scheduled=*/false))
		{
			this->NotifyAddonUpdateChecked(this->GetName(), EUpdateCheckResult::Failed);
			return;
		}

		if (!this->IsUpdateAvailable())
		{
			this->NotifyAddonUpdateChecked(this->GetName(), EUpdateCheckResult::UpToDate);
			return;
		}

		bool isUpdated = this->ShouldUpdate() && this->UpdateInternal();

		if (this->IsUpdateAvailable())
		{
			this->NotifyAddonUpdateChecked(this->GetName(), EUpdateCheckResult::Available);
			return;
		}

		/* The remote file was newer, but identical. */
		if (!isUpdated)
		{
			this->NotifyAddonUpdateChecked(this->GetName(), EUpdateCheckResult::UpToDate);
			return;
		}

		/* UpdateInternal already notified that it takes effect after restarting. */
		if (this->IsLoaded() && this->IsStateLocked()) { return; }

		this->NotifyAddonUpdateChecked(this->GetName(), EUpdateCheckResult::Updated);
	}

	void CAddon::OnUpdateChecked()
	{
		if (!this->IsUpdateAvailable()) { return; }

		if (this->ShouldUpdate())
		{
			/* Applied here, so the Update action is only queued on demand. */
			this->UpdateInternal();
		}
		else if (this->Config->UpdateMode == EUpdateMode::Notify)
		{
			this->NotifyAddonUpdateAvailable(this->GetName());
		}
	}

	void CAddon::UpdateRequestedInternal()
	{
		std::string url;

		{
			const std::lock_guard<std::mutex> lock(this->ActionQueue->Mutex);
			std::swap(url, this->RequestedUpdateURL);
		}

		/* Several requests can be queued, the first action takes the latest URL. */
		if (url.empty()) { return; }

		if (!this->NexusAddonDefV1 || !this->Config || this->IsUninstalled()) { return; }

		if (this->NexusAddonDefV1->Provider != EUpdateProvider::Self)
		{
			this->LogWarning(
				"Ignored update request. Provider is %s, not Self. (%s)",
				ToString(this->NexusAddonDefV1->Provider),
				this->Location.string().c_str()
			);
			return;
		}

		if (Core::Url::GetHost(url).empty())
		{
			this->LogWarning("Ignored update request. Invalid URL \"%s\". (%s)", url.c_str(), this->Location.string().c_str());
			return;
		}

		bool isKnown = this->IsUpdateAvailable();

		this->UpdateLocal.clear();
		this->UpdateRemote = url;
		this->UpdateRemoteSHA256.clear();
		this->UpdateRemoteSize = 0;
		this->UpdateRemoteDate = 0;
		this->Flags |= EAddonFlags::UpdateAvailable;

		this->LogInfo(
			"Update requested by \"%s\".\n\tLocal: %s\n\tRemote: %s",
			this->Location.string().c_str(),
			this->NexusAddonDefV1->Version.string().c_str(),
			url.c_str()
		);

		/* An addon may request on every check of its own, notify only once. */
		if (!isKnown || this->ShouldUpdate())
		{
			this->OnUpdateChecked();
		}
	}

	void CAddon::UpdateBeforeFirstLoad()
	{
		HMODULE mapped = nullptr;

		if (this->IsArcExtension())
		{
			/* ArcDPS may have loaded it by itself. */
			if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, this->Location.c_str(), &mapped)) { return; }
		}
		else
		{
			if (!this->HasInterface(EAddonInterfaces::Nexus) || !this->NexusAddonDefV1) { return; }

			if (!this->NexusAddonDefV1->HasMinimumRequirements()) { return; }
		}

		if (this->IsFileLocked())
		{
			this->LogDebug("Not updating before the first load. Module is still mapped. (%s)", this->Location.string().c_str());
			return;
		}

		if (this->IsDuplicate()) { return; }

		if (!this->Config && this->NexusAddonDefV1)
		{
			this->Config = this->ConfigMgr->RegisterConfig(this->NexusAddonDefV1->Signature);
		}

		if (!this->Config || !this->Config->LastLoadState || !this->ShouldUpdate()) { return; }

		this->CheckUpdateInternal(/*scheduled=*/true);

		Engine::MD5_t md5 = Core::Crypt::MD5FromFile(this->Location);

		/* Block the replaced version, otherwise ShouldLoad blocks the update of a volatile addon after a game update. */
		if (!md5.empty() && md5 != this->GetMD5() && this->Config->DisableVersion.empty())
		{
			this->Config->DisableVersion = this->GetMD5().string();
		}
	}

	bool CAddon::FetchLibraryEntry(LibraryAddon_t& aOut)
	{
		Services::CHttpClient* client = this->HttpClients->Get("https://api.raidcore.gg");

		Services::HttpResponse_t response = client->Get(std::format("/gw2/addons/0x{:08X}", static_cast<uint32_t>(this->GetSignature())));

		/* 404 means the addon is not listed. */
		if (!response.Success())
		{
			if (response.StatusCode != 404)
			{
				this->LogWarning(
					"Update check via the addon library failed for \"%s\".\n\tError: %s",
					this->Location.string().c_str(),
					response.Error.c_str()
				);
			}
			return false;
		}

		aOut = LibraryAddon_t(response.ContentJSON());

		return aOut.Signature == static_cast<uint32_t>(this->GetSignature());
	}

	void CAddon::CompareRemoteDate(const LibraryRelease_t& aRemote)
	{
		long long localDate = Core::GetLastWriteTime(this->Location);

		bool isNewer = localDate != 0 && aRemote.PublishedAt > localDate;

		if (isNewer && !aRemote.SHA256.empty() && Core::Crypt::ToHex(Core::Crypt::SHA256FromFile(this->Location)) == aRemote.SHA256)
		{
			/* Remembers that this file is the remote one. */
			Core::SetLastWriteTime(this->Location, aRemote.PublishedAt);
			isNewer = false;
		}

		if (!isNewer)
		{
			this->LogDebug(
				"No update for \"%s\" by date.\n\tLocal: %lld\n\tRemote: %lld",
				this->Location.string().c_str(),
				localDate,
				aRemote.PublishedAt
			);
			return;
		}

		this->UpdateRemote       = aRemote.DownloadURL;
		this->UpdateRemoteSHA256 = aRemote.SHA256;
		this->UpdateRemoteSize   = aRemote.Size;
		this->UpdateRemoteDate   = aRemote.PublishedAt;
		this->Flags |= EAddonFlags::UpdateAvailable;

		this->LogInfo(
			"Update available for \"%s\" by date.\n\tLocal: %lld\n\tRemote: %lld",
			this->Location.string().c_str(),
			localDate,
			aRemote.PublishedAt
		);
	}

	bool CAddon::CheckArcExtensionUpdate()
	{
		LibraryAddon_t listing{};

		if (!this->FetchLibraryEntry(listing)) { return false; }

		if (!listing.HasRelease)
		{
			/* A repository without a listed release has no file to check. */
			if (Core::Url::GetHost(listing.DownloadURL).empty() || Core::Str::Contains(listing.DownloadURL, "https://github.com"))
			{
				return false;
			}

			return this->CheckUpdateViaDirect(listing.DownloadURL);
		}

		if (listing.LatestRelease.PublishedAt == 0)
		{
			this->LogDebug("Library lists no release date. (%s)", this->Location.string().c_str());
			return false;
		}

		/* By date: the versions of extensions follow no common format. */
		this->CompareRemoteDate(listing.LatestRelease);
		return true;
	}

	bool CAddon::CheckUpdateViaLibrary()
	{
		LibraryAddon_t listing{};

		if (!this->FetchLibraryEntry(listing)) { return false; }

		if (!listing.HasRelease && !listing.HasPrerelease)
		{
			this->LogDebug("Library lists no installable release, using the update link. (%s)", this->Location.string().c_str());
			return false;
		}

		Config_t* config = this->GetConfig();

		const LibraryRelease_t* target = nullptr;
		Core::Version_t targetVersion{};

		auto consider = [&](const LibraryRelease_t& aRelease)
		{
			try
			{
				Core::Version_t version(aRelease.Tag);

				if (!target || version > targetVersion)
				{
					target = &aRelease;
					targetVersion = version;
				}
			}
			catch (...) {}
		};

		if (listing.HasRelease)
		{
			consider(listing.LatestRelease);
		}

		if (listing.HasPrerelease && config && config->AllowPreReleases)
		{
			consider(listing.LatestPrerelease);
		}

		if (target && targetVersion > this->NexusAddonDefV1->Version)
		{
			this->UpdateRemote       = target->DownloadURL;
			this->UpdateRemoteSHA256 = target->SHA256;
			this->UpdateRemoteSize   = target->Size;
			this->Flags |= EAddonFlags::UpdateAvailable;

			this->LogInfo(
				"Update available for \"%s\" via library.\n\tLocal: %s\n\tRemote: %s",
				this->Location.string().c_str(),
				this->NexusAddonDefV1->Version.string().c_str(),
				targetVersion.string().c_str()
			);
		}
		else
		{
			this->LogDebug(
				"No update for \"%s\" via library.\n\tLocal: %s\n\tRemote: %s",
				this->Location.string().c_str(),
				this->NexusAddonDefV1->Version.string().c_str(),
				target ? targetVersion.string().c_str() : "(no release with a valid version tag)"
			);
		}

		return true;
	}

	bool CAddon::CheckUpdateViaGitHub()
	{
		assert(!this->NexusAddonDefV1->GetUpdateLink().empty());

		Services::CHttpClient* client = this->HttpClients->Get("https://api.github.com");

		Services::HttpResponse_t response = client->Get("/repos" + Core::Url::GetEndpoint(this->NexusAddonDefV1->GetUpdateLink()) + "/releases");

		Config_t* config = this->GetConfig();

		if (!response.Success())
		{
			this->LogWarning(
				"Update check failed: Couldn't fetch releases for \"%s\".\n\tError: %s",
				this->NexusAddonDefV1->GetUpdateLink().c_str(),
				response.Error.c_str()
			);

			return false;
		}

		std::string targetUrl;
		Core::Version_t targetVersion{};

		for (json& release : response.ContentJSON())
		{
			/* sanity checks */
			if (release["prerelease"].is_null()) { continue; }
			if (release["tag_name"].is_null()) { continue; }
			if (release["assets"].is_null()) { continue; }

			/* if pre - releases are disabled, but it is one->skip */
			if (!config->AllowPreReleases && release["prerelease"].get<bool>()) { continue; }

			std::string tagName = release["tag_name"].get<std::string>();
			Core::Version_t version{};

			try
			{
				version = Core::Version_t(tagName);
			}
			catch (...)
			{
				continue;
			}

			/* skip, if this release we have is the same or older than the one we had found before */
			if (version <= targetVersion) { continue; }

			for (json& asset : release["assets"])
			{
				/* small sanity check */
				if (asset["name"].is_null()) { continue; }
				if (asset["browser_download_url"].is_null()) { continue; }

				if (Core::HasExtension(asset["name"].get<std::string>(), ".dll"))
				{
					targetUrl = asset["browser_download_url"].get<std::string>();
					targetVersion = version;
					break;
				}
			}
		}

		if (targetVersion > this->NexusAddonDefV1->Version)
		{
			this->UpdateRemote = targetUrl;
			this->Flags |= EAddonFlags::UpdateAvailable;

			this->LogInfo(
				"Update available for \"%s\" via GitHub.\n\tLocal: %s\n\tRemote: %s",
				this->Location.string().c_str(),
				this->NexusAddonDefV1->Version.string().c_str(),
				targetVersion.string().c_str()
			);
		}
		else
		{
			this->LogDebug(
				"No update for \"%s\" via GitHub.\n\tLocal: %s\n\tRemote: %s",
				this->Location.string().c_str(),
				this->NexusAddonDefV1->Version.string().c_str(),
				targetVersion == Core::Version_t{} ? "(no release with a valid version tag and .dll asset)" : targetVersion.string().c_str()
			);
		}

		return true;
	}

	bool CAddon::CheckUpdateViaDirect(const std::string& aURL)
	{
		assert(!aURL.empty());

		Services::CHttpClient* client = this->HttpClients->Get(aURL);

		Services::HttpResponse_t response = client->GetHeaders(Core::Url::GetEndpoint(aURL));

		if (response.Success() && response.LastModified != 0)
		{
			LibraryRelease_t remote{};
			remote.DownloadURL = aURL;
			remote.PublishedAt = response.LastModified;

			this->CompareRemoteDate(remote);
			return true;
		}

		response = client->Get(Core::Url::GetEndpoint(aURL) + ".md5");

		if (!response.Success())
		{
			this->LogTrace(
				"Update check failed: Couldn't get MD5 for \"%s\" from \"%s\".\n\tError: %s\nAttempting with .md5sum.",
				this->Location.string().c_str(),
				aURL.c_str(),
				response.Error.c_str()
			);

			response = client->Get(Core::Url::GetEndpoint(aURL) + ".md5sum");
		}

		if (!response.Success())
		{
			this->LogWarning(
				"Update check failed: Couldn't get MD5 for \"%s\" from \"%s\".\n\tError: %s",
				this->Location.string().c_str(),
				aURL.c_str(),
				response.Error.c_str()
			);

			return false;
		}

		assert(response.Content.length() >= MD5_LENGTH);

		std::vector<uint8_t> vmd5;

		/* Interpret pairs of hex string. */
		for (size_t i = 0; i < response.Content.length(); i += 2)
		{
			if (vmd5.size() >= MD5_LENGTH)
			{
				break; // this is not md5, we got more bytes than 16 -> abort
			}

			std::string str{};
			str += response.Content[i];
			str += response.Content[i + 1];

			unsigned char byte = (unsigned char)strtol(str.c_str(), NULL, 16);

			vmd5.push_back(byte);
		}

		Engine::MD5_t md5 = vmd5;

		if (md5 != this->GetMD5())
		{
			this->UpdateRemote = aURL;
			this->Flags |= EAddonFlags::UpdateAvailable;

			this->LogInfo(
				"Update available for \"%s\" via direct link.\n\tLocal MD5: %s\n\tRemote MD5: %s",
				this->Location.string().c_str(),
				this->GetMD5().string().c_str(),
				md5.string().c_str()
			);
		}
		else
		{
			this->LogDebug(
				"No update for \"%s\" via direct link.\n\tMD5: %s",
				this->Location.string().c_str(),
				md5.string().c_str()
			);
		}

		return true;
	}

	bool CAddon::UpdateInternal()
	{
		this->LogTrace("CAddon::UpdateInternal(%s)", this->Location.string().c_str());

		if (!this->IsUpdateAvailable())
		{
			this->LogDebug("Can't update. No update available. (%s)", this->Location.string().c_str());
			return false;
		}

		assert(!this->UpdateLocal.empty() || !this->UpdateRemote.empty());

		/* If the update is already locally available, just apply it. */
		if (!this->UpdateLocal.empty())
		{
			if (!this->ApplyLocalUpdate())
			{
				return false;
			}
		}
		else if (!this->UpdateRemote.empty())
		{
			if (!this->DownloadUpdate())
			{
				return false;
			}
		}

		this->UpdateLocal.clear();
		this->UpdateRemote.clear();
		this->Flags &= ~EAddonFlags::UpdateAvailable;

		this->LogInfo(
			"Updated addon. (%s)",
			this->Location.string().c_str()
		);

		if (this->IsLoaded() && this->IsStateLocked())
		{
			this->NotifyAddonUpdatedRestart(this->GetName());
		}

		return true;
	}

	bool CAddon::ApplyLocalUpdate()
	{
		assert(!this->UpdateLocal.empty());

		/* <GW2>/addons/Nexus/Temp/<filename>_<random>.dll.old */
		std::filesystem::path tmpOld = this->TempDirectory / (this->Location.stem().string() + std::format("_{:08X}", rand()) + ".dll.old");

		/* Try renaming .dll to .dll.old. */
		try
		{
			std::filesystem::rename(this->Location, tmpOld);
		}
		catch (std::filesystem::filesystem_error fErr)
		{
			this->LogWarning(
				"Update failed: Couldn't move \"%s\" to \"%s\".",
				this->Location.string().c_str(),
				tmpOld.string().c_str()
			);
			return false;
		}

		/* Try renaming .dll.update to .dll. */
		try
		{
			std::filesystem::rename(this->UpdateLocal, this->Location);
		}
		catch (std::filesystem::filesystem_error fErr)
		{
			this->LogWarning(
				"Update failed: Couldn't move \"%s\" to \"%s\".",
				this->UpdateLocal.string().c_str(),
				this->Location.string().c_str()
			);

			/* Try reverting .dll.old to .dll. */
			try
			{
				std::filesystem::rename(tmpOld, this->Location);
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				this->LogWarning(
					"Update failed: Couldn't move \"%s\" to \"%s\".",
					tmpOld.string().c_str(),
					this->Location.string().c_str()
				);
				return false;
			}

			return false;
		}

		return true;
	}

	bool CAddon::DownloadUpdate()
	{
		assert(!this->UpdateRemote.empty());

		/* <GW2>/addons/Nexus/Temp/<filename>_<random>.dll */
		std::filesystem::path tmpDownload = this->TempDirectory / (this->Location.stem().string() + std::format("_{:08X}", rand()) + ".dll");

		Services::CHttpClient* client = this->HttpClients->Get(this->UpdateRemote);

		Services::HttpResponse_t response = client->Download(tmpDownload, Core::Url::GetEndpoint(this->UpdateRemote));

		if (!response.Success())
		{
			this->LogWarning(
				"Update failed: Couldn't download \"%s\" to \"%s\".\n\tError: %s",
				this->UpdateRemote.c_str(),
				tmpDownload.string().c_str(),
				response.Error.c_str()
			);

			return false;
		}

		const std::string& expectedSHA256 = this->UpdateRemoteSHA256;
		const int64_t      expectedSize   = this->UpdateRemoteSize;

		std::error_code ec;
		uintmax_t actualSize = expectedSize > 0 ? std::filesystem::file_size(tmpDownload, ec) : 0;
		bool sizeMismatch = expectedSize > 0 && actualSize != static_cast<uintmax_t>(expectedSize);
		std::string actualSHA256 = !sizeMismatch && !expectedSHA256.empty()
			? Core::Crypt::ToHex(Core::Crypt::SHA256FromFile(tmpDownload))
			: "";
		bool hashMismatch = !actualSHA256.empty() && actualSHA256 != expectedSHA256;

		if (ec || sizeMismatch || hashMismatch)
		{
			this->LogWarning(
				"Update failed: Download of \"%s\" does not match the listed release. (%s)\n\tSize: expected %lld, got %llu\n\tSHA256: expected %s, got %s",
				this->UpdateRemote.c_str(),
				this->Location.string().c_str(),
				expectedSize,
				ec ? 0ull : static_cast<unsigned long long>(actualSize),
				expectedSHA256.empty() ? "(none)" : expectedSHA256.c_str(),
				actualSHA256.empty() ? "(not checked)" : actualSHA256.c_str()
			);

			try
			{
				std::filesystem::remove(tmpDownload);
			}
			catch (...) {}

			return false;
		}

		/* Neither a self requested update nor a newer date tells that the file is an addon, or different. */
		if (this->UpdateRemoteDate != 0 || (this->NexusAddonDefV1 && this->NexusAddonDefV1->Provider == EUpdateProvider::Self))
		{
			if (Core::Windows::ReadExports(tmpDownload).Architecture != Core::Windows::ARCH_CURRENT)
			{
				this->LogWarning(
					"Update failed: Download of \"%s\" is not a DLL for this architecture. (%s)",
					this->UpdateRemote.c_str(),
					this->Location.string().c_str()
				);
				std::filesystem::remove(tmpDownload, ec);
				return false;
			}

			/* Compared to the file on disk: a state-locked addon keeps requesting the update it already got. */
			if (Core::Crypt::MD5FromFile(tmpDownload) == Core::Crypt::MD5FromFile(this->Location))
			{
				this->LogDebug("Update is already installed. (%s)", this->Location.string().c_str());

				if (this->UpdateRemoteDate != 0)
				{
					Core::SetLastWriteTime(this->Location, this->UpdateRemoteDate);
				}

				this->UpdateRemote.clear();
				this->Flags &= ~EAddonFlags::UpdateAvailable;
				std::filesystem::remove(tmpDownload, ec);
				return false;
			}
		}

		if (this->UpdateRemoteDate != 0)
		{
			Core::SetLastWriteTime(tmpDownload, this->UpdateRemoteDate);
		}

		this->UpdateLocal = tmpDownload;
		this->UpdateRemote.clear();
		this->UpdateRemoteSHA256.clear();
		this->UpdateRemoteSize = 0;

		if (!this->ApplyLocalUpdate())
		{
			return false;
		}

		return true;
	}
}
