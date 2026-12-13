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
#include <psapi.h>

#include "Core/Logging/LogApi.h"
#include "Core/Logging/LogWriter.h"
#include "Core/Logging/Windows/LogConsole.h"
#include "Core/Platform/Common/CmdLine.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Services/Preferences/PrefContext.h"
#include "Engine/Diagnostics/Profiler.h"

namespace Raidcore::Engine
{
	/* Owned, but never destroyed by a static destructor: a runtime that was not destroyed is leaked. */
	static CRuntime* s_Runtime = nullptr;

	void CRuntime::Select(std::unique_ptr<CRuntime> aRuntime)
	{
		assert(!s_Runtime);
		s_Runtime = aRuntime.release();
	}

	void CRuntime::Destroy(const char* aReason)
	{
		CRuntime* runtime = s_Runtime;

		if (!runtime) { return; }

		s_Runtime = nullptr;

		/* Before the delete: the shutdown steps call into the derived runtime. */
		if (!runtime->Shutdown(aReason))
		{
			/* Leaked with every component: an abandoned addon may still call into any of them. */
			return;
		}

		delete runtime;
	}

	CRuntime* CRuntime::Get()
	{
		return s_Runtime;
	}

	CRuntime::CRuntime(std::string aUserAgent)
		: OwnedPaths(std::make_unique<CPaths>())
		, UserAgent(std::move(aUserAgent))
	{
		this->Paths = this->OwnedPaths.get();
	}

	CRuntime::~CRuntime() = default;

	void CRuntime::Initialize()
	{
		/* Set before any work: hooking re-enters through the proxy on the same thread. */
		if (this->IsStarted)
		{
			return;
		}

		this->IsStarted = true;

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

		Core::LogInfo(CH_CORE, "Command line: %s", GetCommandLineA());

		/* Allocate console logger, if requested. */
		if (Core::CmdLine::HasArgument("-ggconsole"))
		{
			this->ConsoleLogger = std::make_unique<Core::CConsoleLogger>(Core::ELogLevel::ALL);
			Core::CLogApi::Get()->Register(this->ConsoleLogger.get());
		}

		/* Allocate log writer. */
#ifdef _DEBUG
		this->FileLogger = std::make_unique<Core::CFileLogger>(Core::ELogLevel::ALL, this->GetLogPath());
#else
		this->FileLogger = std::make_unique<Core::CFileLogger>(Core::ELogLevel::INFO, this->GetLogPath());
#endif
		Core::CLogApi::Get()->Register(this->FileLogger.get());

		this->OnStart();
	}

	bool CRuntime::Shutdown(const char* aReason)
	{
		if (!this->IsInitialized)
		{
			return true;
		}

		Graphics::CTextureLoader* texapi = this->GetTextureService();

		Core::LogCritical(CH_CORE, "SHUTDOWN BEGIN | Reason: %s", aReason);

		this->Detach();

		/* Requests in flight fail now, so joining the threads below does not wait on the network. */
		this->StopHttpClients();

		/* Addons unload while every service they call into still exists. */
		this->OnBeforeUnload();

		if (!this->GetLoader()->Shutdown())
		{
			/* Joining the workers would wait on the abandoned addons, and their threads may still use any service.
			 * The process is exiting, so everything stays alive; only the log is flushed. */
			Core::LogCritical(CH_CORE, "SHUTDOWN ABANDONED | Addons did not unload in time.");
			this->FlushLoggers();
			return false;
		}

		/* Joins the workers. */
		Clockwork::Context::Destroy();

		texapi->Shutdown();

		this->Registry.Destroy();
		this->Paths = nullptr;

		Core::LogInfo(CH_CORE, "SHUTDOWN END");

		this->FlushLoggers();

		return true;
	}

	void CRuntime::FlushLoggers()
	{
		/* The writer flushes in its destructor; later messages stay in the log api only. */
		Core::CLogApi::Get()->Deregister(this->FileLogger.get());
		this->FileLogger.reset();

		Core::CLogApi::Get()->Deregister(this->ConsoleLogger.get());
		this->ConsoleLogger.reset();
	}

	void CRuntime::RegisterEngineComponents()
	{
		/* First, so it is destroyed last. */
		this->Registry.Register<CPaths>([this](CResolver&)
		{
			return std::move(this->OwnedPaths);
		});

		/* Early, so it measures the other components from construction to destruction. */
		this->Registry.Register<Diagnostics::CProfiler>([](CResolver&)
		{
			return std::make_unique<Diagnostics::CProfiler>(Core::CmdLine::HasArgument("-ggdev"));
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
			return std::make_unique<CHttpClientPool>(aResolver.Get<CPaths>()->GetCommonDirectory(), this->UserAgent);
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
