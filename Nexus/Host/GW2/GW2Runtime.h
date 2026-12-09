///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GW2Runtime.h
/// Description  :  Contains the Guild Wars 2 runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <memory>

#include "Engine/Graphics/Renderer/RdrWindowNotify.h"
#include "Engine/Runtime/Runtime.h"
#include "Host/GW2/Addons/AddonDispatcher.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "Host/GW2/Addons/Library/LibManager.h"
#include "Host/GW2/ArcDPS/ArcApi.h"
#include "Host/GW2/Events/EvtRouter.h"
#include "Host/GW2/Hooks/HkGameWindow.h"
#include "Host/GW2/Inputs/GameBinds/GbApi.h"
#include "Host/GW2/Inputs/MouseResetFix.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/UiContext.h"
#include "UI/GW2/GameUi.h"

namespace Raidcore::GW2
{
	class CRuntime : public Engine::CRuntime, public Engine::Graphics::IWindowNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the selected runtime as the Guild Wars 2 runtime.
		///----------------------------------------------------------------------------------------------------
		static CRuntime* Get();

		CRuntime(HMODULE aModule);
		~CRuntime() override;

		GW2::CEventRouter* GetEventRouter();

		GW2::CLibraryMgr* GetAddonLibrary();

		GW2::CGameBindsApi* GetGameBindsApi();

		GW2::CMouseResetFix* GetMouseResetFix();

		GW2::Hooks::CGameWindow* GetGameWindow();

		///----------------------------------------------------------------------------------------------------
		/// GetUIContext:
		/// 	Returns the UI, nullptr before the window is known and after DestroyUi.
		///----------------------------------------------------------------------------------------------------
		UI::CUiContext* GetUIContext();

		///----------------------------------------------------------------------------------------------------
		/// GetGameUi:
		/// 	Returns the Guild Wars 2 UI, nullptr before the window is known and after DestroyUi.
		///----------------------------------------------------------------------------------------------------
		GW2::CGameUi* GetGameUi();

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Creates the UI the first time the window is known.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

		GW2::CMumbleReader* GetMumbleReader();

		GW2::CUpdater* GetSelfUpdater();

		GW2::ArcDPS::CArcApi* GetArcApi();

		GW2::CConfigMgr* GetCfgMgr();

		GW2::CAddonDispatcher* GetAddonDispatcher();

		protected:
		void Migrate() override;

		void RegisterComponents(Engine::CComponentRegistry* aRegistry) override;

		void RegisterAddonTypes(Engine::CLoader* aLoader) override;

		///----------------------------------------------------------------------------------------------------
		/// Attach:
		/// 	Hooks the swap chain and the crash filter through MinHook.
		///----------------------------------------------------------------------------------------------------
		void Attach() override;

		void OnStart() override;

		///----------------------------------------------------------------------------------------------------
		/// Detach:
		/// 	Disables every hook and restores the window procedure.
		///----------------------------------------------------------------------------------------------------
		void Detach() override;

		void OnBeforeUnload() override;

		///----------------------------------------------------------------------------------------------------
		/// DestroyUi:
		/// 	Destroys the Guild Wars 2 UI, then the UI.
		///----------------------------------------------------------------------------------------------------
		void DestroyUi() override;

		private:
		std::unique_ptr<UI::CUiContext> UiContext;
		std::unique_ptr<GW2::CGameUi>   GameUi;
	};
}
