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
#include <shlobj.h>

#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Core/Platform/Common/CmdLine.h"
#include "Core/Platform/Common/File.h"
#include "Core/Platform/Common/Path.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Build/BuildInfo.h"
#include "Host/GW2/Hooks/HkCrashFilter.h"
#include "Host/GW2/Hooks/Hooks.h"
#include "Host/GW2/Multibox/Multibox.h"
#include "Migrations/Migrations.h"
#include "Resources/Resources.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Services/Hooking/minhook/mh_hook.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// CreateConfigMgr:
	/// 	Creates the addon config manager; -ggaddons selects a custom config or a whitelist.
	///----------------------------------------------------------------------------------------------------
	static std::unique_ptr<GW2::CConfigMgr> CreateConfigMgr(const Engine::CPaths* aPaths)
	{
		std::filesystem::path cfgpath      = aPaths->GetDataDirectory() / "AddonConfig.json";
		std::vector<uint32_t> cfgwhitelist = {};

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

		return std::make_unique<GW2::CConfigMgr>(cfgpath, cfgwhitelist);
	}

	CRuntime* CRuntime::Get()
	{
		return static_cast<CRuntime*>(Engine::CRuntime::Get());
	}

	CRuntime::CRuntime(HMODULE aModule)
		: Engine::CRuntime(aModule)
	{
		char documents[MAX_PATH]{};
		SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, SHGFP_TYPE_CURRENT, documents);
		this->DocumentsDirectory = documents;
	}

	CRuntime::~CRuntime()
	{
	}

	void CRuntime::Migrate()
	{
		Migrations::Run(this->GetPaths());
	}

	std::filesystem::path CRuntime::GetLogPath()
	{
		if (!Core::CmdLine::HasArgument("-mumble"))
		{
			return Engine::CRuntime::GetLogPath();
		}

		std::string filename = "Nexus_";
		filename.append(Core::CmdLine::GetArgumentValue("-mumble"));
		filename.append(".log");

		return this->GetPaths()->GetDataDirectory() / filename;
	}

	void CRuntime::RegisterComponents(Engine::CComponentRegistry* aRegistry)
	{
		aRegistry->Register<GW2::CConfigMgr>([](Engine::CResolver& aResolver)
		{
			return CreateConfigMgr(aResolver.Get<Engine::CPaths>());
		});

		aRegistry->Register<GW2::CAddonDispatcher>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CAddonDispatcher>(aResolver.Get<Engine::Graphics::RenderContext_t>());
		});

		aRegistry->Register<GW2::ArcDPS::CArcApi>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::ArcDPS::CArcApi>(aResolver.Get<Engine::CPaths>());
		});

		aRegistry->Register<GW2::CLibraryMgr>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CLibraryMgr>(aResolver.Get<Engine::CLoader>(), aResolver.Get<Engine::CPaths>());
		});

		aRegistry->Register<GW2::CGameBindsApi>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CGameBindsApi>(
				aResolver.Get<Engine::Input::CRawInputApi>(),
				aResolver.Get<Engine::Graphics::RenderContext_t>(),
				aResolver.Get<Engine::CPaths>()->GetDataDirectory() / "GameBinds.xml"
			);
		});

		aRegistry->Register<GW2::CMouseResetFix>([](Engine::CResolver&)
		{
			return std::make_unique<GW2::CMouseResetFix>();
		});

		aRegistry->Register<GW2::CEventRouter>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CEventRouter>(aResolver.Get<Engine::CEventApi>());
		});

		/* Shares the Mumble and NexusLink resources before addons load. */
		aRegistry->Register<GW2::CMumbleReader>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CMumbleReader>(
				aResolver.Get<Engine::CDataLinkApi>(),
				aResolver.Get<Engine::CEventApi>()
			);
		});

		aRegistry->Register<GW2::CNexusLinkMgr>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CNexusLinkMgr>(
				aResolver.Get<Engine::CDataLinkApi>(),
				aResolver.Get<GW2::CMumbleReader>()
			);
		});

		aRegistry->Register<GW2::Hooks::CGameWindow>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::Hooks::CGameWindow>(
				aResolver.Get<Engine::Graphics::RenderContext_t>(),
				aResolver.Get<Engine::CDataLinkApi>(),
				aResolver.Get<Engine::CEventApi>()
			);
		});

		/* Created with the runtime, so it can lock this instance and update. */
		aRegistry->Register<GW2::CUpdater>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CUpdater>(aResolver.Get<Engine::CPaths>(), aResolver.Get<Engine::CHttpClientPool>());
		});

		/* Last, so it is destroyed first. Its backend is set up on the window notification. */
		aRegistry->Register<UI::CUiContext>([](Engine::CResolver& aResolver)
		{
			return std::make_unique<UI::CUiContext>(
				aResolver.Get<Engine::CPaths>(),
				aResolver.Get<Engine::Graphics::RenderContext_t>(),
				aResolver.Get<Engine::Input::CInputBindApi>(),
				aResolver.Get<Engine::CLoader>()
			);
		});

		aRegistry->Register<GW2::CGameUi>([this](Engine::CResolver& aResolver)
		{
			return std::make_unique<GW2::CGameUi>(
				this->GetVersion(),
				this->GetBuild(),
				aResolver.Get<Engine::Graphics::RenderContext_t>(),
				aResolver.Get<Engine::Graphics::CTextureLoader>(),
				aResolver.Get<Engine::CDataLinkApi>(),
				aResolver.Get<Engine::Input::CInputBindApi>(),
				aResolver.Get<Engine::CLoader>(),
				aResolver.Get<GW2::CConfigMgr>(),
				aResolver.Get<GW2::CLibraryMgr>(),
				aResolver.Get<GW2::CGameBindsApi>(),
				aResolver.Get<GW2::CMouseResetFix>(),
				aResolver.Get<GW2::CUpdater>(),
				this->DocumentsDirectory / "Guild Wars 2" / "InputBinds",
				aResolver.Get<UI::CUiContext>()
			);
		});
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
		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [readme = this->GetPaths()->GetDataDirectory() / "THIRDPARTYSOFTWAREREADME.TXT"](Clockwork::CancellationToken aToken)
		{
			std::span<const uint8_t> notices = Resources::ThirdPartyNotices.GetBytes();

			if (!notices.empty())
			{
				Core::WriteFileAtomic(readme, notices);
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
		/* Disabled, not removed: a thread still inside a detour returns through its trampoline. */
		MH_DisableHook(MH_ALL_HOOKS);

		if (this->GetRendererCtx()->Window.Handle && GW2::Hooks::Target::WndProc)
		{
			SetWindowLongPtr(this->GetRendererCtx()->Window.Handle, GWLP_WNDPROC, (LONG_PTR)GW2::Hooks::Target::WndProc);
		}
	}

	void CRuntime::OnBeforeUnload()
	{
		this->GetCfgMgr()->SaveConfigs();
	}

	GW2::CEventRouter* CRuntime::GetEventRouter()
	{
		return this->GetRegistry()->Get<GW2::CEventRouter>();
	}

	GW2::CLibraryMgr* CRuntime::GetAddonLibrary()
	{
		return this->GetRegistry()->Get<GW2::CLibraryMgr>();
	}

	GW2::CGameBindsApi* CRuntime::GetGameBindsApi()
	{
		return this->GetRegistry()->Get<GW2::CGameBindsApi>();
	}

	GW2::CMouseResetFix* CRuntime::GetMouseResetFix()
	{
		return this->GetRegistry()->Get<GW2::CMouseResetFix>();
	}

	GW2::Hooks::CGameWindow* CRuntime::GetGameWindow()
	{
		return this->GetRegistry()->Get<GW2::Hooks::CGameWindow>();
	}

	UI::CUiContext* CRuntime::GetUIContext()
	{
		return this->GetRegistry()->Get<UI::CUiContext>();
	}

	GW2::CGameUi* CRuntime::GetGameUi()
	{
		return this->GetRegistry()->Get<GW2::CGameUi>();
	}

	GW2::CMumbleReader* CRuntime::GetMumbleReader()
	{
		return this->GetRegistry()->Get<GW2::CMumbleReader>();
	}

	GW2::CUpdater* CRuntime::GetSelfUpdater()
	{
		return this->GetRegistry()->Get<GW2::CUpdater>();
	}

	GW2::ArcDPS::CArcApi* CRuntime::GetArcApi()
	{
		return this->GetRegistry()->Get<GW2::ArcDPS::CArcApi>();
	}

	GW2::CConfigMgr* CRuntime::GetCfgMgr()
	{
		return this->GetRegistry()->Get<GW2::CConfigMgr>();
	}

	GW2::CAddonDispatcher* CRuntime::GetAddonDispatcher()
	{
		return this->GetRegistry()->Get<GW2::CAddonDispatcher>();
	}
}
