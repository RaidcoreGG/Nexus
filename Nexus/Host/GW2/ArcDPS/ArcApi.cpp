///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcApi.cpp
/// Description  :  API to call native ArcDPS functions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ArcApi.h"

#include <algorithm>
#include <cassert>
#include <utility>

#include "ArcBridge.h"
#include "ArcExtensionDef.h"
#include "Core/Basics/Str.h"
#include "Core/Platform/Windows/Exe/ExeModule.h"
#include "Host/GW2/Addons/AddonDispatcher.h"
#include "Services/Async/Clockwork/Clockwork.h"

namespace Raidcore::GW2::ArcDPS
{
	/* The ArcDPS callback takes no context. */
	static CArcApi* s_ArcApi = nullptr;

	static void s_ReceiveExtension(ArcDPS::ExtensionDefRaw_t* aExtensionDef)
	{
		if (!s_ArcApi) { return; }

		s_ArcApi->ReceiveExtension(aExtensionDef);
	}

	/* The config is stored as JSON, which has to be UTF-8. Extensions may use the system code page. */
	static std::string GetText(const char* aText)
	{
		if (!aText) { return ""; }

		if (*aText && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, aText, -1, nullptr, 0) == 0)
		{
			return Core::Str::ConvertMBToUTF8(aText);
		}

		return aText;
	}

	/* ArcDPS does not tell the module, but the callbacks are part of it. */
	static HMODULE GetExtensionModule(const ArcDPS::ExtensionDefRaw_t& aExtensionDef)
	{
		for (void* callback : {
			aExtensionDef.WndProc,
			aExtensionDef.Combat,
			aExtensionDef.Render,
			aExtensionDef.RenderOptionsTab,
			aExtensionDef.CombatLocal,
			aExtensionDef.WndProcFiltered,
			aExtensionDef.RenderOptionsWindow
		})
		{
			HMODULE module = nullptr;

			if (callback && GetModuleHandleExW(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				static_cast<LPCWSTR>(callback),
				&module
			))
			{
				return module;
			}
		}

		return nullptr;
	}

	CArcApi::CArcApi(const Engine::CPaths* aPaths, const Engine::CLoader* aLoader) : Core::ILogChannel("ArcDPS")
	{
		assert(aPaths);
		assert(aLoader);

		this->Paths  = aPaths;
		this->Loader = aLoader;

		s_ArcApi = this;

		/* The dispatcher starts loading addons, an ArcDPS that is already loaded takes precedence over them. */
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Attach<Engine::NotifyBefore<GW2::CAddonDispatcher>>();
		this->INotifyHandler<GW2::IAddonStateNotifyHandler>::Attach();
	}

	CArcApi::~CArcApi()
	{
		this->INotifyHandler<GW2::IAddonStateNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Detach();

		s_ArcApi = nullptr;

		this->Release();
	}

	bool CArcApi::IsInitialized()
	{
		return this->Module != nullptr;
	}

	bool CArcApi::IsReady() const
	{
		return this->HasScanned;
	}

	void CArcApi::OnWindowNotify()
	{
		/* Only once: later windows would race the addon threads. */
		if (this->IsStartupChecked) { return; }

		this->IsStartupChecked = true;
		this->DetectExternal();
	}

	void CArcApi::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		if (aSignature != ArcDPS::SIGNATURE) { return; }

		if (aState == GW2::EAddonStateNotify::Unloaded)
		{
			/* Raised before the addon frees its module, our reference would keep it mapped. */
			if (this->IsNexusAddon)
			{
				this->Release();
			}

			return;
		}

		if (aState != GW2::EAddonStateNotify::Loaded) { return; }

		if (this->IsInitialized())
		{
			this->LogWarning("ArcDPS was loaded as a Nexus addon, but is already loaded from elsewhere.");
			return;
		}

		Engine::IAddon* addon = this->Loader->GetRunning(aSignature);

		if (!addon) { return; }

		if (!this->Initialize(addon->GetModule()))
		{
			this->LogWarning("ArcDPS was loaded as a Nexus addon, but functions are missing. It cannot be used.");
			return;
		}

		this->IsNexusAddon = true;
		this->LogInfo("Detected ArcDPS as Nexus addon.");
	}

	void CArcApi::DetectExternal()
	{
		struct Candidate_t
		{
			std::filesystem::path Path;
			const char*           Source;
		};

		const Candidate_t candidates[] =
		{
			{ this->Paths->GetRootDirectory()   / "d3d11.dll",                  "game proxy" },
			{ this->Paths->GetRootDirectory()   / "d3d11_chainload.dll",        "chainload" },
			{ this->Paths->GetAddonsDirectory() / "arcdps/gw2addon_arcdps.dll", "Addon Loader addon" }
		};

		for (const Candidate_t& candidate : candidates)
		{
			std::filesystem::path path = candidate.Path;
			path.make_preferred();

			/* Nexus itself may be at one of the paths, it does not have the exports. */
			HMODULE module = GetModuleHandleW(path.c_str());

			if (module && this->Initialize(module))
			{
				this->LogInfo("Detected ArcDPS as %s.", candidate.Source);
				return;
			}
		}
	}

	bool CArcApi::Initialize(HMODULE aArcdpsModule)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (!this->BuildFunctionTable(aArcdpsModule)) { return false; }

		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(aArcdpsModule), &this->Module))
		{
			this->Module    = nullptr;
			this->Functions = {};
			return false;
		}

		/* ArcDPS scans the game directory after its startup and warns if Nexus is already registered by then. */
		Clockwork::Delay(BRIDGE_REGISTER_DELAY, [this](Clockwork::CancellationToken aToken)
		{
			this->RegisterBridge();
		});

		return true;
	}

	void CArcApi::RegisterBridge()
	{
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			if (!this->IsInitialized()) { return; }

			if (CArcBridge::IsRegistered())
			{
				this->LogInfo("Loaded by ArcDPS as extension.");
			}
			else
			{
				ArcDPS::EAddExtResult result = this->Functions.AddExtension(Core::Windows::GetCurrentModule());

				if (CArcBridge::IsRegistered())
				{
					this->LogInfo("Registered as ArcDPS extension. Result: %d", static_cast<int32_t>(result));
				}
				else
				{
					this->LogWarning("Could not register as ArcDPS extension, combat events are not raised. Result: %d", static_cast<int32_t>(result));
				}
			}

			this->PollExtensions();
			this->HasScanned = true;
		}

		this->NotifyArcState(EArcStateNotify::Ready);
	}

	void CArcApi::Release()
	{
		HMODULE module = nullptr;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			std::swap(module, this->Module);

			this->Functions    = {};
			this->IsNexusAddon = false;
			this->HasScanned   = false;

			const std::lock_guard<std::mutex> extensionsLock(this->ExtensionsMutex);
			this->Extensions.clear();
		}

		if (!module) { return; }

		FreeLibrary(module);

		this->NotifyArcState(EArcStateNotify::Unloaded);
	}

	std::filesystem::path CArcApi::GetArcIniPath()
	{
		if (!this->IsInitialized()) { return std::filesystem::path(); }

		std::filesystem::path path = this->Functions.GetArcIniPath();
		return path;
	}

	void CArcApi::LogToFile(char* aMessage)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.LogToFile(aMessage);
	}

	void CArcApi::LogToWindow(char* aMessage)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.LogToWindow(aMessage);
	}

	ArcDPS::Colors_t CArcApi::GetColors()
	{
		ArcDPS::Colors_t colors{};

		if (!this->IsInitialized()) { return colors; }

		this->Functions.GetColors(&colors);
		return colors;
	}

	ArcDPS::UiFlags_t CArcApi::GetUIFlags()
	{
		if (!this->IsInitialized()) { return ArcDPS::UiFlags_t(); }

		return this->Functions.GetUIFlags();
	}

	ArcDPS::Modifiers_t CArcApi::GetModifiers()
	{
		if (!this->IsInitialized()) { return ArcDPS::Modifiers_t(); }

		return this->Functions.GetModifiers();
	}

	void CArcApi::AddEvent(ArcDPS::CombatEvent_t* aEvent, uint32_t aSignature)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.AddEvent(aEvent, aSignature);
	}

	void CArcApi::AddCombatEvent(ArcDPS::CombatEvent_t* aEvent, uint32_t aSignature)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.AddCombatEvent(aEvent, aSignature);
	}

	ArcDPS::EAddExtResult CArcApi::AddExtension(HMODULE aModule, ArcDPS::ExtensionDef_t& aOutExtension)
	{
		aOutExtension = {};

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (!this->IsInitialized()) { return ArcDPS::EAddExtResult::NotInitialized; }

		const std::vector<ArcDPS::ExtensionDef_t> before = this->PollExtensions();

		auto known = std::ranges::find(before, aModule, &ArcDPS::ExtensionDef_t::Module);

		if (known != before.end())
		{
			aOutExtension = *known;
			return ArcDPS::EAddExtResult::Success;
		}

		ArcDPS::EAddExtResult result = this->Functions.AddExtension(aModule);

		const std::vector<ArcDPS::ExtensionDef_t> after = this->PollExtensions();

		auto added = std::ranges::find(after, aModule, &ArcDPS::ExtensionDef_t::Module);

		if (added == after.end())
		{
			/* The module is unknown if the extension has no callbacks of its own, but it is the one that is new. */
			added = std::ranges::find_if(after, [&before](const ArcDPS::ExtensionDef_t& aExtension)
			{
				return !std::ranges::contains(before, aExtension.Signature, &ArcDPS::ExtensionDef_t::Signature);
			});
		}

		if (added != after.end())
		{
			aOutExtension = *added;
			aOutExtension.Module = aModule;
		}

		return result;
	}

	bool CArcApi::RemoveExtension(uint32_t aSignature)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (!this->IsInitialized()) { return true; }

		this->Functions.RemoveExtension(aSignature);

		return !std::ranges::contains(this->PollExtensions(), aSignature, &ArcDPS::ExtensionDef_t::Signature);
	}

	std::vector<ArcDPS::ExtensionDef_t> CArcApi::GetExtensions() const
	{
		const std::lock_guard<std::mutex> lock(this->ExtensionsMutex);

		return this->Extensions;
	}

	std::vector<ArcDPS::ExtensionDef_t> CArcApi::PollExtensions()
	{
		this->Polled.clear();
		this->Functions.ListExtensions(s_ReceiveExtension);

		const std::lock_guard<std::mutex> lock(this->ExtensionsMutex);

		for (const ArcDPS::ExtensionDef_t& extension : this->Polled)
		{
			if (!std::ranges::contains(this->Extensions, extension.Signature, &ArcDPS::ExtensionDef_t::Signature))
			{
				this->LogDebug("Extension loaded: %s %s (0x%08X)", extension.Name.c_str(), extension.Build.c_str(), extension.Signature);
			}
		}

		this->Extensions = std::move(this->Polled);
		this->Polled.clear();

		return this->Extensions;
	}

	void CArcApi::ReceiveExtension(ArcDPS::ExtensionDefRaw_t* aExtensionDef)
	{
		if (!aExtensionDef || aExtensionDef->Signature == 0) { return; }

		/* Nexus itself. */
		if (aExtensionDef->Signature == BRIDGE_SIGNATURE) { return; }

		this->Polled.push_back(ArcDPS::ExtensionDef_t
		{
			.Signature = aExtensionDef->Signature,
			.Name      = GetText(aExtensionDef->Name),
			.Build     = GetText(aExtensionDef->Build),
			.Module    = GetExtensionModule(*aExtensionDef)
		});
	}

	bool CArcApi::BuildFunctionTable(HMODULE aArcdpsModule)
	{
		FuncTable_t funcs{};

		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetArcIniPath,   "e0")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.LogToFile,       "e3")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetColors,       "e5")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetUIFlags,      "e6")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetModifiers,    "e7")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.LogToWindow,     "e8")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.AddEvent,        "e9")               == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.AddCombatEvent,  "e10")              == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.AddExtension,    "addextension2")    == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.RemoveExtension, "removeextension2") == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.ListExtensions,  "listextension")    == false) { return false; }

		/* Store the built function table. */
		this->Functions = funcs;

		return true;
	}
}
