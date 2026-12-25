///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GW2Runtime.h
/// Description  :  Contains the Guild Wars 2 runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <memory>

#include "Engine/Runtime/Runtime.h"
#include "Host/GW2/Addons/AddonDispatcher.h"
#include "Host/GW2/Addons/API/ApiBuilder.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "Host/GW2/Addons/Library/LibManager.h"
#include "Host/GW2/ArcDPS/ArcApi.h"
#include "Host/GW2/ArcDPS/ArcBridge.h"
#include "Host/GW2/Build/BuildInfo.h"
#include "Host/GW2/Events/EvtRouter.h"
#include "Host/GW2/Hooks/HkGameWindow.h"
#include "Host/GW2/Inputs/GameBinds/GbApi.h"
#include "Host/GW2/Inputs/MouseResetFix.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "Host/GW2/NexusLink/NxlManager.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/UiContext.h"
#include "UI/GW2/GameUi.h"

namespace Raidcore::GW2
{
	class CRuntime : public Engine::CRuntime
	{
		public:
		CRuntime();
		~CRuntime() override;

		protected:
		void Migrate() override;

		///----------------------------------------------------------------------------------------------------
		/// GetLogPath:
		/// 	Returns the log file, one per Mumble link name with -mumble, so multiboxed clients do not share it.
		///----------------------------------------------------------------------------------------------------
		std::filesystem::path GetLogPath() override;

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

		private:
		std::filesystem::path DocumentsDirectory;
	};
}
