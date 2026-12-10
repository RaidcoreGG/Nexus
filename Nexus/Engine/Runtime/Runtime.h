///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Runtime.h
/// Description  :  Contains the game-agnostic runtime, the base of every game runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <filesystem>
#include <memory>
#include <string>

#include "Core/Platform/Windows/Exe/ExeCrashHandler.h"
#include "Core/Versioning/Version.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Engine/Inputs/RawInput/RiApi.h"
#include "Engine/Loader/Loader.h"
#include "Engine/Networking/HttpClientPool.h"
#include "Engine/Runtime/ComponentRegistry.h"
#include "Engine/Runtime/Paths.h"
#include "Proxy/PxyEnum.h"
#include "Services/Networking/HttpClient.h"

namespace Raidcore::Engine
{
	constexpr const char* CH_CORE = "Core";

	///----------------------------------------------------------------------------------------------------
	/// CRuntime Class
	/// 	Owns the game-agnostic services and runs startup and shutdown. A game runtime derives from it
	/// 	and adds its own services and steps through the protected hooks.
	///----------------------------------------------------------------------------------------------------
	class CRuntime
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Select:
		/// 	Sets the runtime of the game Nexus was loaded into. Called once, on DLL_PROCESS_ATTACH.
		///----------------------------------------------------------------------------------------------------
		static void Select(std::unique_ptr<CRuntime> aRuntime);

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the selected runtime.
		///----------------------------------------------------------------------------------------------------
		static CRuntime* Get();

		CRuntime(CRuntime const&)       = delete;
		void operator=(CRuntime const&) = delete;

		virtual ~CRuntime();

		///----------------------------------------------------------------------------------------------------
		/// Initialize:
		/// 	Starts the runtime, once. Returns early for -ggvanilla.
		///----------------------------------------------------------------------------------------------------
		void Initialize(Proxy::EProxyFunction aEntryFunction);

		///----------------------------------------------------------------------------------------------------
		/// Shutdown:
		/// 	Shuts the runtime down, once. Does nothing if Initialize returned early.
		///----------------------------------------------------------------------------------------------------
		void Shutdown(unsigned int aReason);

		///----------------------------------------------------------------------------------------------------
		/// GetRegistry:
		/// 	Returns the component registry: created in Initialize before Attach, destroyed in Shutdown.
		///----------------------------------------------------------------------------------------------------
		CComponentRegistry* GetRegistry();

		Core::Version_t const& GetVersion();

		const char* GetBuild();

		HMODULE GetModule();

		DWORD GetModuleSize();

		///----------------------------------------------------------------------------------------------------
		/// GetPaths:
		/// 	Returns the game-agnostic paths: created with the runtime, a component from Initialize on,
		/// 	nullptr after Shutdown.
		///----------------------------------------------------------------------------------------------------
		CPaths* GetPaths();

		Core::Windows::CCrashHandler* GetCrashHandler();

		Graphics::RenderContext_t* GetRendererCtx();

		Graphics::CTextureLoader* GetTextureService();

		CDataLinkApi* GetDataLink();

		CEventApi* GetEventApi();

		CLoader* GetLoader();

		Input::CRawInputApi* GetRawInputApi();

		Input::CInputBindApi* GetInputBindApi();

		Services::CHttpClient* GetHttpClient(std::string aURL, bool aDisableCache = false);

		///----------------------------------------------------------------------------------------------------
		/// StopHttpClients:
		/// 	Stops every HTTP client, including ones created afterwards, so no request blocks shutdown.
		///----------------------------------------------------------------------------------------------------
		void StopHttpClients();

		protected:
		CRuntime(HMODULE aModule);

		///----------------------------------------------------------------------------------------------------
		/// Migrate:
		/// 	Upgrades files left by older versions, before the preferences are loaded.
		///----------------------------------------------------------------------------------------------------
		virtual void Migrate() {}

		///----------------------------------------------------------------------------------------------------
		/// GetLogPath:
		/// 	Returns the file the log writer writes to.
		///----------------------------------------------------------------------------------------------------
		virtual std::filesystem::path GetLogPath();

		///----------------------------------------------------------------------------------------------------
		/// RegisterComponents:
		/// 	Registers the game's components, after the engine's and before they are created.
		///----------------------------------------------------------------------------------------------------
		virtual void RegisterComponents(CComponentRegistry* aRegistry) {}

		///----------------------------------------------------------------------------------------------------
		/// RegisterAddonTypes:
		/// 	Registers the addon file types with the loader, after the components are created. Each
		/// 	registration queues a scan that picks up the files of that type.
		///----------------------------------------------------------------------------------------------------
		virtual void RegisterAddonTypes(CLoader* aLoader) = 0;

		///----------------------------------------------------------------------------------------------------
		/// Attach:
		/// 	Attaches Nexus to the game, e.g. through hooks or the game's own entry points. The game's
		/// 	first frame or window then starts the loader.
		///----------------------------------------------------------------------------------------------------
		virtual void Attach() = 0;

		///----------------------------------------------------------------------------------------------------
		/// OnStart:
		/// 	Starts the game's services and startup tasks, once Clockwork and the log writers exist.
		///----------------------------------------------------------------------------------------------------
		virtual void OnStart() {}

		///----------------------------------------------------------------------------------------------------
		/// Detach:
		/// 	Stops the game from calling into Nexus, first on shutdown. A call already in progress may
		/// 	still be running.
		///----------------------------------------------------------------------------------------------------
		virtual void Detach() = 0;

		///----------------------------------------------------------------------------------------------------
		/// OnBeforeUnload:
		/// 	Called on shutdown before the addons unload.
		///----------------------------------------------------------------------------------------------------
		virtual void OnBeforeUnload() {}

		private:
		///----------------------------------------------------------------------------------------------------
		/// RegisterEngineComponents:
		/// 	Registers the game-agnostic components.
		///----------------------------------------------------------------------------------------------------
		void RegisterEngineComponents();

		HMODULE                                       Module        = nullptr;
		DWORD                                         ModuleSize    = 0;
		/* Needed before the registry creates its components, which then takes ownership. */
		std::unique_ptr<CPaths>                       OwnedPaths;
		CPaths*                                       Paths         = nullptr;

		Proxy::EProxyFunction                         EntryFunction  = Proxy::EProxyFunction::NONE;
		bool                                          IsInitialized  = false;
		unsigned int                                  ShutdownReason = 0;

		CComponentRegistry                            Registry;
	};
}
