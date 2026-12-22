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
#include "Engine/Notifier/Notifier.h"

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

		this->LogApi = std::make_unique<Core::CLogApi>();

		this->Migrate();

		/* Loaded before the components that own settings exist. */
		this->Preferences = std::make_unique<Services::CPreferences>();
		this->Preferences->Init(this->Paths->GetDataDirectory() / "Settings.json");

		/* Components may queue tasks from their constructors. */
		Clockwork::Context::Create();

		this->RegisterEngineComponents();
		this->RegisterComponents(&this->Registry);

		/* Before attaching, so every component is subscribed before the game can raise a notification. */
		this->Registry.Create();
		LogNotifyOrder();

		this->RegisterAddonTypes(this->Registry.Get<CLoader>());

		this->Attach();

		this->IsInitialized = true;

		Core::LogInfo(CH_CORE, "Command line: %s", GetCommandLineA());

		/* Allocate console logger, if requested. */
		if (Core::CmdLine::HasArgument("-ggconsole"))
		{
			this->ConsoleLogger = std::make_unique<Core::CConsoleLogger>(Core::ELogLevel::ALL);
			this->LogApi->Register(this->ConsoleLogger.get());
		}

		/* Allocate log writer. */
#ifdef _DEBUG
		this->FileLogger = std::make_unique<Core::CFileLogger>(Core::ELogLevel::ALL, this->GetLogPath());
#else
		this->FileLogger = std::make_unique<Core::CFileLogger>(Core::ELogLevel::INFO, this->GetLogPath());
#endif
		this->LogApi->Register(this->FileLogger.get());

		this->OnStart();
	}

	bool CRuntime::Shutdown(const char* aReason)
	{
		if (!this->IsInitialized)
		{
			return true;
		}

		Graphics::CTextureLoader* texapi = this->Registry.Get<Graphics::CTextureLoader>();

		Core::LogCritical(CH_CORE, "SHUTDOWN BEGIN | Reason: %s", aReason);

		this->Detach();

		/* Requests in flight fail now, so joining the threads below does not wait on the network. */
		this->Registry.Get<CHttpClientPool>()->Stop();

		/* Addons unload while every service they call into still exists. */
		this->OnBeforeUnload();

		if (!this->Registry.Get<CLoader>()->Shutdown())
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
		this->LogApi->Deregister(this->FileLogger.get());
		this->FileLogger.reset();

		this->LogApi->Deregister(this->ConsoleLogger.get());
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
}
