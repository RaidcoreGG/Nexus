///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Context.cpp
/// Description  :  Contains the main context.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Context.h"

#include <cstdint>
#include <psapi.h>
#include <stdexcept>

#include "Build/Branch.h"
#include "Core/Platform/Common/Path.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Index/Index.h"
#include "Core/Platform/Common/CmdLine.h"
#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"
#include "Build/Version.h"

namespace Raidcore::GW2
{
	CContext* CContext::GetContext()
	{
		static CContext s_Context;
		return &s_Context;
	}

	CContext::CContext()
	{
		this->Attach();
	}

	Core::Version_t const& CContext::GetVersion()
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

	const char* CContext::GetBuild()
	{
#ifdef _DEBUG
		return "debug/" BRANCH_NAME;
#else
		return "release/" BRANCH_NAME;
#endif
	}

	void CContext::SetModule(HMODULE aModule)
	{
		assert(!this->Module);
		this->Module = aModule;

		MODULEINFO moduleInfo{};
		GetModuleInformation(GetCurrentProcess(), this->Module, &moduleInfo, sizeof(moduleInfo));
		this->ModuleSize = moduleInfo.SizeOfImage;
	}

	HMODULE CContext::GetModule()
	{
		return this->Module;
	}

	DWORD CContext::GetModuleSize()
	{
		return this->ModuleSize;
	}

	Core::Windows::CCrashHandler* CContext::GetCrashHandler()
	{
		static Core::Windows::CCrashHandler s_CrashHandler = Core::Windows::CCrashHandler(
			GW2::Index(GW2::EPath::CrashLog),
			GW2::Index(GW2::EPath::CrashStack)
		);
		return &s_CrashHandler;
	}

	Engine::Graphics::RenderContext_t* CContext::GetRendererCtx()
	{
		static Engine::Graphics::RenderContext_t s_RendererCtx = Engine::Graphics::RenderContext_t();
		return &s_RendererCtx;
	}

	Engine::Graphics::CTextureLoader* CContext::GetTextureService()
	{
		static Engine::Graphics::CTextureLoader s_TextureApi = Engine::Graphics::CTextureLoader(
			this->GetRendererCtx(),
			GW2::Index(GW2::EPath::DIR_TEXTURES),
			[this](const std::string& aURL) { return this->GetHttpClient(aURL, /*disablecache=*/ true); }
		);
		return &s_TextureApi;
	}

	Engine::CDataLinkApi* CContext::GetDataLink()
	{
		static Engine::CDataLinkApi s_DataLinkApi = Engine::CDataLinkApi();
		return &s_DataLinkApi;
	}

	Engine::CEventApi* CContext::GetEventApi()
	{
		static Engine::CEventApi s_EventApi = Engine::CEventApi(
			this->GetLoader()
		);
		return &s_EventApi;
	}

	GW2::CEventRouter* CContext::GetEventRouter()
	{
		static GW2::CEventRouter s_EventRouter = GW2::CEventRouter(
			this->GetEventApi()
		);
		return &s_EventRouter;
	}

	Engine::CLoader* CContext::GetLoader()
	{
		static Engine::CLoader s_Loader = Engine::CLoader(
			GW2::Index(GW2::EPath::DIR_ADDONS)
		);
		return &s_Loader;
	}

	GW2::CLibraryMgr* CContext::GetAddonLibrary()
	{
		static GW2::CLibraryMgr s_LibraryMgr = GW2::CLibraryMgr(
			this->GetLoader()
		);
		return &s_LibraryMgr;
	}

	Engine::Input::CRawInputApi* CContext::GetRawInputApi()
	{
		static Engine::Input::CRawInputApi s_RawInputApi = Engine::Input::CRawInputApi();
		return &s_RawInputApi;
	}

	Engine::Input::CInputBindApi* CContext::GetInputBindApi()
	{
		static Engine::Input::CInputBindApi s_InputBindApi = Engine::Input::CInputBindApi(
			GW2::Index(GW2::EPath::InputBinds)
		);
		return &s_InputBindApi;
	}

	GW2::CGameBindsApi* CContext::GetGameBindsApi()
	{
		static GW2::CGameBindsApi s_GameBindsApi = GW2::CGameBindsApi(
			this->GetRawInputApi(),
			this->GetRendererCtx(),
			GW2::Index(GW2::EPath::GameBinds)
		);
		return &s_GameBindsApi;
	}

	GW2::CMouseResetFix* CContext::GetMouseResetFix()
	{
		static GW2::CMouseResetFix s_MouseResetFix = GW2::CMouseResetFix();
		return &s_MouseResetFix;
	}

	GW2::Hooks::CGameWindow* CContext::GetGameWindow()
	{
		static GW2::Hooks::CGameWindow s_GameWindow = GW2::Hooks::CGameWindow(
			this->GetRendererCtx(),
			this->GetLoader(),
			this->GetDataLink(),
			this->GetEventApi()
		);
		return &s_GameWindow;
	}

	UI::CUiContext* CContext::GetUIContext()
	{
		return this->UiContext.get();
	}

	GW2::CGameUi* CContext::GetGameUi()
	{
		return this->GameUi.get();
	}

	void CContext::OnWindowNotify()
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

	void CContext::DestroyUi()
	{
		this->GameUi.reset();
		this->UiContext.reset();
	}

	GW2::CMumbleReader* CContext::GetMumbleReader()
	{
		static GW2::CMumbleReader s_MumbleReader = GW2::CMumbleReader(
			this->GetDataLink(),
			this->GetEventApi()
		);
		return &s_MumbleReader;
	}

	Services::CHttpClient* CContext::GetHttpClient(std::string aURL, bool aDisableCache)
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

		std::filesystem::path cachedir = GW2::Index(GW2::EPath::DIR_COMMON) / baseurl_noprotocol;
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

	GW2::CUpdater* CContext::GetSelfUpdater()
	{
		static GW2::CUpdater s_SelfUpdater = GW2::CUpdater();
		return &s_SelfUpdater;
	}

	GW2::ArcDPS::CArcApi* CContext::GetArcApi()
	{
		static GW2::ArcDPS::CArcApi s_ArcApi = GW2::ArcDPS::CArcApi();
		return &s_ArcApi;
	}

	GW2::CConfigMgr* CContext::GetCfgMgr()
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

	void CContext::StopHttpClients()
	{
		const std::lock_guard<std::mutex> lock(this->HttpClientMutex);

		this->IsHttpStopped = true;

		for (auto& [url, client] : this->HttpClients)
		{
			client->Stop();
		}
	}

	CContext::~CContext()
	{
		this->Detach();

		const std::lock_guard<std::mutex> lock(this->HttpClientMutex);

		for (auto it = this->HttpClients.begin(); it != this->HttpClients.end();)
		{
			/* Deallocate client. */
			delete it->second;

			/* Erase entry. */
			it = this->HttpClients.erase(it);
		}
	}
}
