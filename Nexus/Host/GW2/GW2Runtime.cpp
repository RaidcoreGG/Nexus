///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GW2Runtime.cpp
/// Description  :  Contains the Guild Wars 2 runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "GW2Runtime.h"

#include <cstdint>
#include <span>
#include <stdexcept>

#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Core/Platform/Common/CmdLine.h"
#include "Core/Platform/Common/File.h"
#include "Core/Platform/Common/Path.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Build/BuildInfo.h"
#include "Host/GW2/Hooks/HkCrashFilter.h"
#include "Host/GW2/Hooks/Hooks.h"
#include "Host/GW2/Index/Index.h"
#include "Host/GW2/Multibox/Multibox.h"
#include "Migrations/Migrations.h"
#include "Resources/Resources.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Services/Hooking/minhook/mh_hook.h"

namespace Raidcore::GW2
{
	static Engine::RuntimePaths_t CreatePaths(HMODULE aModule)
	{
		GW2::CreateIndex(aModule);

		Engine::RuntimePaths_t paths{};
		paths.Module     = GW2::Index(GW2::EPath::NexusDLL);
		paths.Addons     = GW2::Index(GW2::EPath::DIR_ADDONS);
		paths.Common     = GW2::Index(GW2::EPath::DIR_COMMON);
		paths.Textures   = GW2::Index(GW2::EPath::DIR_TEXTURES);
		paths.InputBinds = GW2::Index(GW2::EPath::InputBinds);
		paths.Settings   = GW2::Index(GW2::EPath::Settings);
		paths.CrashLog   = GW2::Index(GW2::EPath::CrashLog);
		paths.CrashStack = GW2::Index(GW2::EPath::CrashStack);

		/* Multibox-friendly log file. */
		if (Core::CmdLine::HasArgument("-mumble"))
		{
			std::string filename = "Nexus_";
			filename.append(Core::CmdLine::GetArgumentValue("-mumble"));
			filename.append(".log");
			paths.Log = GW2::Index(GW2::EPath::DIR_NEXUS) / filename;
		}
		else
		{
			paths.Log = GW2::Index(GW2::EPath::Log);
		}

		return paths;
	}

	CRuntime* CRuntime::Get()
	{
		return static_cast<CRuntime*>(Engine::CRuntime::Get());
	}

	CRuntime::CRuntime(HMODULE aModule)
		: Engine::CRuntime(aModule, CreatePaths(aModule))
	{
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Attach();
	}

	CRuntime::~CRuntime()
	{
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Detach();
	}

	void CRuntime::OnProcessDetach()
	{
		/* If we have the window handle and we have an original (target) wndproc. */
		if (this->GetRendererCtx()->Window.Handle && GW2::Hooks::Target::WndProc)
		{
			/* Reset wndproc back to the original target. */
			SetWindowLongPtr(this->GetRendererCtx()->Window.Handle, GWLP_WNDPROC, (LONG_PTR)GW2::Hooks::Target::WndProc);
		}
	}

	void CRuntime::Migrate()
	{
		Migrations::Run();
	}

	void CRuntime::RegisterAddonTypes(Engine::CLoader* aLoader)
	{
		aLoader->RegisterType(L".dll", GW2::IAddonFactory);
	}

	void CRuntime::Attach()
	{
		MH_Initialize();
		GW2::Hooks::HookIDXGISwapChain();
		GW2::Hooks::HookCrashFilter(this->GetCrashHandler());
	}

	void CRuntime::OnStart()
	{
		/* Created here so it can lock this instance and update. */
		this->GetSelfUpdater();

		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [](Clockwork::CancellationToken aToken)
		{
			std::span<const uint8_t> notices = Resources::ThirdPartyNotices.GetBytes();

			if (!notices.empty())
			{
				Core::WriteFileAtomic(GW2::Index(GW2::EPath::ThirdPartySoftwareReadme), notices);
			}
		});

		Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [this](Clockwork::CancellationToken aToken)
		{
			GW2::CLibraryMgr* libmgr = this->GetAddonLibrary();
			libmgr->AddSource("https://api.raidcore.gg/gw2/addons");
			libmgr->SetCategorySource("https://api.raidcore.gg/gw2/addons/categories");
			libmgr->Update();

			Clockwork::Schedule(GW2::LIBRARY_REFRESH_INTERVAL, [libmgr](Clockwork::CancellationToken aToken)
			{
				libmgr->Update();
			}, std::chrono::steady_clock::now() + GW2::LIBRARY_REFRESH_INTERVAL);
		});

		/* Prefetch game build. */
		Clockwork::Run<void>(Clockwork::ETaskPriority::Immediate, [](Clockwork::CancellationToken aToken)
		{
			GW2::GetGameBuild();
		});

		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [](Clockwork::CancellationToken aToken)
		{
			GW2::Multibox::KillMutex();
			Core::LogInfo(Engine::CH_CORE, "Multibox State: %d", GW2::Multibox::GetState());
		});
	}

	void CRuntime::Detach()
	{
		/* Disabled, not uninitialized: the render thread may still be inside a hook. */
		MH_DisableHook(MH_ALL_HOOKS);

		/* Addons unloading next may still crash or reset the crash filter. */
		GW2::Hooks::ReattachCrashFilter();
	}

	void CRuntime::OnBeforeUnload()
	{
		this->GetCfgMgr()->SaveConfigs();
	}

	GW2::CEventRouter* CRuntime::GetEventRouter()
	{
		static GW2::CEventRouter s_EventRouter = GW2::CEventRouter(
			this->GetEventApi()
		);
		return &s_EventRouter;
	}

	GW2::CLibraryMgr* CRuntime::GetAddonLibrary()
	{
		static GW2::CLibraryMgr s_LibraryMgr = GW2::CLibraryMgr(
			this->GetLoader()
		);
		return &s_LibraryMgr;
	}

	GW2::CGameBindsApi* CRuntime::GetGameBindsApi()
	{
		static GW2::CGameBindsApi s_GameBindsApi = GW2::CGameBindsApi(
			this->GetRawInputApi(),
			this->GetRendererCtx(),
			GW2::Index(GW2::EPath::GameBinds)
		);
		return &s_GameBindsApi;
	}

	GW2::CMouseResetFix* CRuntime::GetMouseResetFix()
	{
		static GW2::CMouseResetFix s_MouseResetFix = GW2::CMouseResetFix();
		return &s_MouseResetFix;
	}

	GW2::Hooks::CGameWindow* CRuntime::GetGameWindow()
	{
		static GW2::Hooks::CGameWindow s_GameWindow = GW2::Hooks::CGameWindow(
			this->GetRendererCtx(),
			this->GetLoader(),
			this->GetDataLink(),
			this->GetEventApi()
		);
		return &s_GameWindow;
	}

	UI::CUiContext* CRuntime::GetUIContext()
	{
		return this->UiContext.get();
	}

	GW2::CGameUi* CRuntime::GetGameUi()
	{
		return this->GameUi.get();
	}

	void CRuntime::OnWindowNotify()
	{
		if (this->UiContext) { return; }

		this->UiContext = std::make_unique<UI::CUiContext>(
			GW2::Index(GW2::EPath::DIR_FONTS),
			GW2::Index(GW2::EPath::GlyphCache),
			this->GetRendererCtx(),
			this->GetInputBindApi(),
			this->GetLoader()
		);

		this->GameUi = std::make_unique<GW2::CGameUi>(
			this->GetVersion(),
			this->GetBuild(),
			this->GetRendererCtx(),
			this->GetTextureService(),
			this->GetDataLink(),
			this->GetInputBindApi(),
			this->GetLoader(),
			this->GetCfgMgr(),
			this->GetAddonLibrary(),
			this->GetGameBindsApi(),
			this->GetMouseResetFix(),
			this->GetSelfUpdater(),
			this->UiContext.get()
		);
	}

	void CRuntime::DestroyUi()
	{
		this->GameUi.reset();
		this->UiContext.reset();
	}

	GW2::CMumbleReader* CRuntime::GetMumbleReader()
	{
		static GW2::CMumbleReader s_MumbleReader = GW2::CMumbleReader(
			this->GetDataLink(),
			this->GetEventApi()
		);
		return &s_MumbleReader;
	}

	GW2::CUpdater* CRuntime::GetSelfUpdater()
	{
		static GW2::CUpdater s_SelfUpdater = GW2::CUpdater();
		return &s_SelfUpdater;
	}

	GW2::ArcDPS::CArcApi* CRuntime::GetArcApi()
	{
		static GW2::ArcDPS::CArcApi s_ArcApi = GW2::ArcDPS::CArcApi();
		return &s_ArcApi;
	}

	GW2::CConfigMgr* CRuntime::GetCfgMgr()
	{
		static std::filesystem::path cfgpath      = GW2::Index(GW2::EPath::AddonConfigDefault);
		static std::vector<uint32_t> cfgwhitelist = {};

		static bool s_CmdLineParsed = [this] {
			if (Core::CmdLine::HasArgument("-ggaddons"))
			{
				std::vector<std::string> idList = Core::Str::Split(Core::CmdLine::GetArgumentValue("-ggaddons"), ",");

				/* If only one entry and it ends with ".json" it's a custom config. */
				if (idList.size() == 1 && Core::HasExtension(idList[0], ".json"))
				{
					cfgpath = idList[0];
				}
				else
				{
					for (std::string addonsig : idList)
					{
						try
						{
							/* 64-bit parse accepts both negative decimal (legacy signed input) and unsigned hex. */
							long long sig = std::stoll(addonsig, nullptr, 0);

							if (sig < INT32_MIN || sig > UINT32_MAX)
							{
								throw std::out_of_range("signature exceeds 32 bits");
							}

							cfgwhitelist.push_back(static_cast<uint32_t>(sig));
						}
						catch (const std::invalid_argument& e)
						{
							Core::LogTrace("Loader", "Invalid argument(-ggaddons) : %s (exc: %s)", addonsig.c_str(), e.what());
						}
						catch (const std::out_of_range& e)
						{
							Core::LogTrace("Loader", "Out of range (-ggaddons): %s (exc: %s)", addonsig.c_str(), e.what());
						}
					}
				}
			}
			return true;
		}();

		static GW2::CConfigMgr s_CfgMgr = GW2::CConfigMgr(
			cfgpath,
			cfgwhitelist
		);
		return &s_CfgMgr;
	}
}
