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
#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Core/Logging/LogWriter.h"
#include "Core/Logging/Windows/LogConsole.h"
#include "Core/Networking/Url.h"
#include "Core/Platform/Common/CmdLine.h"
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

	CRuntime::CRuntime(HMODULE aModule, RuntimePaths_t aPaths)
		: Module(aModule)
		, Paths(std::move(aPaths))
	{
		MODULEINFO moduleInfo{};
		GetModuleInformation(GetCurrentProcess(), this->Module, &moduleInfo, sizeof(moduleInfo));
		this->ModuleSize = moduleInfo.SizeOfImage;
	}

	CRuntime::~CRuntime()
	{
		const std::lock_guard<std::mutex> lock(this->HttpClientMutex);

		for (auto it = this->HttpClients.begin(); it != this->HttpClients.end();)
		{
			/* Deallocate client. */
			delete it->second;

			/* Erase entry. */
			it = this->HttpClients.erase(it);
		}
	}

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
		Services::CPreferences::Get()->Init(this->Paths.Settings);

		/* Before attaching, which starts the loader. */
		this->RegisterAddonTypes(this->GetLoader());

		this->Attach();

		Clockwork::Context::Create();

		this->IsInitialized = true;

		/* Environment info. */
		Core::LogInfo(
			CH_CORE,
			"Game: %s\nModule: %s\nNexus %s %s\nEntry method: %d",
			GetCommandLineA(),
			this->Paths.Module.string().c_str(),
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
		static Core::CFileLogger writer = Core::CFileLogger(Core::ELogLevel::ALL, this->Paths.Log);
#else
		static Core::CFileLogger writer = Core::CFileLogger(Core::ELogLevel::INFO, this->Paths.Log);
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

		this->DestroyUi();
		texapi->Shutdown();

		Core::LogInfo(CH_CORE, "SHUTDOWN END");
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
		static Core::Windows::CCrashHandler s_CrashHandler = Core::Windows::CCrashHandler(
			this->Paths.CrashLog,
			this->Paths.CrashStack
		);
		return &s_CrashHandler;
	}

	Graphics::RenderContext_t* CRuntime::GetRendererCtx()
	{
		static Graphics::RenderContext_t s_RendererCtx = Graphics::RenderContext_t();
		return &s_RendererCtx;
	}

	Graphics::CTextureLoader* CRuntime::GetTextureService()
	{
		static Graphics::CTextureLoader s_TextureApi = Graphics::CTextureLoader(
			this->GetRendererCtx(),
			this->Paths.Textures,
			[this](const std::string& aURL) { return this->GetHttpClient(aURL, /*disablecache=*/ true); }
		);
		return &s_TextureApi;
	}

	CDataLinkApi* CRuntime::GetDataLink()
	{
		static CDataLinkApi s_DataLinkApi = CDataLinkApi();
		return &s_DataLinkApi;
	}

	CEventApi* CRuntime::GetEventApi()
	{
		static CEventApi s_EventApi = CEventApi(
			this->GetLoader()
		);
		return &s_EventApi;
	}

	CLoader* CRuntime::GetLoader()
	{
		static CLoader s_Loader = CLoader(
			this->Paths.Addons
		);
		return &s_Loader;
	}

	Input::CRawInputApi* CRuntime::GetRawInputApi()
	{
		static Input::CRawInputApi s_RawInputApi = Input::CRawInputApi();
		return &s_RawInputApi;
	}

	Input::CInputBindApi* CRuntime::GetInputBindApi()
	{
		static Input::CInputBindApi s_InputBindApi = Input::CInputBindApi(
			this->Paths.InputBinds
		);
		return &s_InputBindApi;
	}

	Services::CHttpClient* CRuntime::GetHttpClient(std::string aURL, bool aDisableCache)
	{
		const std::lock_guard<std::mutex> lock(this->HttpClientMutex);

		std::string baseurl = Core::Url::GetBase(aURL);

		std::string baseurl_noprotocol = baseurl;
		baseurl_noprotocol = Core::Str::Replace(baseurl_noprotocol, "http://", "");
		baseurl_noprotocol = Core::Str::Replace(baseurl_noprotocol, "https://", "");

		auto it = this->HttpClients.find(baseurl_noprotocol);

		if (it != this->HttpClients.end())
		{
			return it->second;
		}

		std::filesystem::path cachedir = this->Paths.Common / baseurl_noprotocol;
		uint32_t cacheLifetime = 30 * 60; // 30 minutes

		if (baseurl == "https://api.raidcore.gg")
		{
			cacheLifetime = 5 * 60; // 5 minutes
		}
		else if (baseurl == "https://api.github.com")
		{
			cacheLifetime = 60 * 60; // 60 minutes
		}

		std::string userAgent = "Nexus/" + this->GetVersion().string() + " (+https://raidcore.gg)";

		Services::CHttpClient* client = aDisableCache
			? new Services::CHttpClient(baseurl, {}, 0, userAgent)
			: new Services::CHttpClient(baseurl, cachedir, cacheLifetime, userAgent);

		if (this->IsHttpStopped)
		{
			client->Stop();
		}

		if (baseurl == "https://api.github.com")
		{
			DWORD length = ::GetEnvironmentVariableA("GH_TOKEN", nullptr, 0);

			if (length > 1)
			{
				std::string token(length, '\0');
				token.resize(::GetEnvironmentVariableA("GH_TOKEN", token.data(), length));
				client->SetBearerToken(token);
				::SecureZeroMemory(token.data(), token.size());
				Core::LogInfo("Networking", "Using GitHub token from GH_TOKEN for api.github.com.");
			}
		}

		this->HttpClients.emplace(baseurl_noprotocol, client);

		return client;
	}

	void CRuntime::StopHttpClients()
	{
		const std::lock_guard<std::mutex> lock(this->HttpClientMutex);

		this->IsHttpStopped = true;

		for (auto& [url, client] : this->HttpClients)
		{
			client->Stop();
		}
	}
}
