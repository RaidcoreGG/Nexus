///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Runtime.cpp
/// Description  :  Contains the game-agnostic runtime, the base of every game runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Runtime.h"

#include <cassert>
#include <cstdint>
#include <format>
#include <psapi.h>

#include "Build/Branch.h"
#include "Build/Version.h"
#include "Core/Logging/LogApi.h"
#include "Core/Logging/LogWriter.h"
#include "Core/Logging/Windows/LogConsole.h"
#include "Core/Platform/Common/CmdLine.h"
#include "Core/Platform/Windows/Exe/ExeModule.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Services/Preferences/PrefContext.h"

namespace Raidcore::Engine
{
	static std::unique_ptr<CRuntime> s_Runtime;

	void CRuntime::Select(std::unique_ptr<CRuntime> aRuntime)
	{
		assert(!s_Runtime);
		s_Runtime = std::move(aRuntime);
	}

	CRuntime* CRuntime::Get()
	{
		return s_Runtime.get();
	}

	CRuntime::CRuntime(HMODULE aModule)
		: Module(aModule)
		, OwnedPaths(std::make_unique<CPaths>())
	{
		this->Paths = this->OwnedPaths.get();

		MODULEINFO moduleInfo{};
		GetModuleInformation(GetCurrentProcess(), this->Module, &moduleInfo, sizeof(moduleInfo));
		this->ModuleSize = moduleInfo.SizeOfImage;
	}

	CRuntime::~CRuntime() = default;

	void CRuntime::Initialize(Proxy::EProxyFunction aEntryFunction)
	{
		/* If an entry function is set, we already initalized. */
		if (this->EntryFunction != Proxy::EProxyFunction::NONE)
		{
			return;
		}

		this->EntryFunction = aEntryFunction;

		if (Core::CmdLine::HasArgument("-ggvanilla"))
		{
			return;
		}

		/* Created first so it is destroyed last: services log from their destructors. */
		Core::CLogApi::Get();

		this->Migrate();

		/* Loaded before the services that own settings exist; namespace-scope settings take the values here. */
		Services::CPreferences::Get()->Init(this->Paths->GetDataDirectory() / "Settings.json");

		/* Components may queue tasks from their constructors. */
		Clockwork::Context::Create();

		this->RegisterEngineComponents();
		this->RegisterComponents(&this->Registry);

		/* Before attaching, so every component is subscribed before the game can raise a notification. */
		this->Registry.Create();

		this->RegisterAddonTypes(this->GetLoader());

		this->Attach();

		this->IsInitialized = true;

		/* Environment info. */
		Core::LogInfo(
			CH_CORE,
			"Game: %s\nModule: %s\nNexus %s %s\nEntry method: %d",
			GetCommandLineA(),
			Core::Windows::GetModulePath(this->Module).string().c_str(),
			this->GetVersion().string().c_str(),
			this->GetBuild(),
			aEntryFunction
		);

		/* Allocate console logger, if requested. */
		if (Core::CmdLine::HasArgument("-ggconsole"))
		{
			static Core::CConsoleLogger console = Core::CConsoleLogger(Core::ELogLevel::ALL);
			Core::CLogApi::Get()->Register(&console);
		}

		/* Allocate log writer. */
#ifdef _DEBUG
		static Core::CFileLogger writer = Core::CFileLogger(Core::ELogLevel::ALL, this->GetLogPath());
#else
		static Core::CFileLogger writer = Core::CFileLogger(Core::ELogLevel::INFO, this->GetLogPath());
#endif
		Core::CLogApi::Get()->Register(&writer);

		this->OnStart();
	}

	void CRuntime::Shutdown(unsigned int aReason)
	{
		/* If a shutdown reason is set, we already shut down. */
		if (this->ShutdownReason != 0)
		{
			return;
		}

		this->ShutdownReason = aReason;

		if (!this->IsInitialized)
		{
			return;
		}

		std::string reasonStr;
		switch (aReason)
		{
			case 1:          { reasonStr = "Reason: DLL_PROCESS_DETACH"; break; }
			case WM_DESTROY: { reasonStr = "Reason: WM_DESTROY";         break; }
			case WM_CLOSE:   { reasonStr = "Reason: WM_CLOSE";           break; }
			case WM_QUIT:    { reasonStr = "Reason: WM_QUIT";            break; }
			default:
			{
				reasonStr = std::format("Reason: Unknown ({})", aReason);
				break;
			}
		}

		Graphics::CTextureLoader* texapi = this->GetTextureService();

		Core::LogCritical(CH_CORE, "SHUTDOWN BEGIN | %s", reasonStr.c_str());

		this->Detach();

		/* Requests in flight fail now, so joining the threads below does not wait on the network. */
		this->StopHttpClients();

		/* Addons unload while every service they call into still exists. */
		this->OnBeforeUnload();
		this->GetLoader()->Shutdown();

		/* Joins the workers. */
		Clockwork::Context::Destroy();

		texapi->Shutdown();

		this->Registry.Destroy();
		this->Paths = nullptr;

		Core::LogInfo(CH_CORE, "SHUTDOWN END");
	}

	void CRuntime::RegisterEngineComponents()
	{
		/* First, so it is destroyed last. */
		this->Registry.Register<CPaths>([this](CResolver&)
		{
			return std::move(this->OwnedPaths);
		});

		this->Registry.Register<Core::Windows::CCrashHandler>([](CResolver& aResolver)
		{
			const std::filesystem::path& nexus = aResolver.Get<CPaths>()->GetDataDirectory();
			return std::make_unique<Core::Windows::CCrashHandler>(nexus / "Crash.log", nexus / "CrashStack.log");
		});

		this->Registry.Register<CDataLinkApi>([](CResolver&)
		{
			return std::make_unique<CDataLinkApi>();
		});

		this->Registry.Register<CHttpClientPool>([this](CResolver& aResolver)
		{
			return std::make_unique<CHttpClientPool>(aResolver.Get<CPaths>()->GetCommonDirectory(), "Nexus/" + this->GetVersion().string() + " (+https://raidcore.gg)");
		});

		this->Registry.Register<Graphics::RenderContext_t>([](CResolver&)
		{
			return std::make_unique<Graphics::RenderContext_t>();
		});

		this->Registry.Register<CLoader>([](CResolver& aResolver)
		{
			return std::make_unique<CLoader>(aResolver.Get<CPaths>()->GetAddonsDirectory());
		});

		this->Registry.Register<CEventApi>([](CResolver& aResolver)
		{
			return std::make_unique<CEventApi>(aResolver.Get<CLoader>());
		});

		this->Registry.Register<Input::CRawInputApi>([](CResolver&)
		{
			return std::make_unique<Input::CRawInputApi>();
		});

		this->Registry.Register<Input::CInputBindApi>([](CResolver& aResolver)
		{
			return std::make_unique<Input::CInputBindApi>(aResolver.Get<CPaths>()->GetDataDirectory() / "InputBinds.json");
		});

		this->Registry.Register<Graphics::CTextureLoader>([](CResolver& aResolver)
		{
			CHttpClientPool* pool = aResolver.Get<CHttpClientPool>();

			return std::make_unique<Graphics::CTextureLoader>(
				aResolver.Get<Graphics::RenderContext_t>(),
				aResolver.Get<CPaths>()->GetDataDirectory() / "Textures",
				[pool](const std::string& aURL) { return pool->Get(aURL, /*disablecache=*/ true); }
			);
		});
	}

	CPaths* CRuntime::GetPaths()
	{
		return this->Paths;
	}

	std::filesystem::path CRuntime::GetLogPath()
	{
		return this->Paths->GetDataDirectory() / "Nexus.log";
	}

	CComponentRegistry* CRuntime::GetRegistry()
	{
		return &this->Registry;
	}

	Core::Version_t const& CRuntime::GetVersion()
	{
		static Core::Version_t version =
		{
			V_MAJOR,
			V_MINOR,
			V_BUILD,
			V_REVISION
		};
		return version;
	}

	const char* CRuntime::GetBuild()
	{
#ifdef _DEBUG
		return "debug/" BRANCH_NAME;
#else
		return "release/" BRANCH_NAME;
#endif
	}

	HMODULE CRuntime::GetModule()
	{
		return this->Module;
	}

	DWORD CRuntime::GetModuleSize()
	{
		return this->ModuleSize;
	}

	Core::Windows::CCrashHandler* CRuntime::GetCrashHandler()
	{
		return this->Registry.Get<Core::Windows::CCrashHandler>();
	}

	Graphics::RenderContext_t* CRuntime::GetRendererCtx()
	{
		return this->Registry.Get<Graphics::RenderContext_t>();
	}

	Graphics::CTextureLoader* CRuntime::GetTextureService()
	{
		return this->Registry.Get<Graphics::CTextureLoader>();
	}

	CDataLinkApi* CRuntime::GetDataLink()
	{
		return this->Registry.Get<CDataLinkApi>();
	}

	CEventApi* CRuntime::GetEventApi()
	{
		return this->Registry.Get<CEventApi>();
	}

	CLoader* CRuntime::GetLoader()
	{
		return this->Registry.Get<CLoader>();
	}

	Input::CRawInputApi* CRuntime::GetRawInputApi()
	{
		return this->Registry.Get<Input::CRawInputApi>();
	}

	Input::CInputBindApi* CRuntime::GetInputBindApi()
	{
		return this->Registry.Get<Input::CInputBindApi>();
	}

	Services::CHttpClient* CRuntime::GetHttpClient(std::string aURL, bool aDisableCache)
	{
		return this->Registry.Get<CHttpClientPool>()->Get(aURL, aDisableCache);
	}

	void CRuntime::StopHttpClients()
	{
		this->Registry.Get<CHttpClientPool>()->Stop();
	}
}
