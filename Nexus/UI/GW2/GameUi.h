///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameUi.h
/// Description  :  Composes the Guild Wars 2 user interface from the UI context.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Core/Versioning/Version.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "UI/GW2/Services/Scaling/GameScaling.h"
#include "UI/UiContext.h"

namespace Raidcore::UI
{
	class CAlerts;
	class CQuickAccess;
}

namespace Raidcore::GW2
{
	class CConfigMgr;
	class CGameBindsApi;
	class CLibraryMgr;
	class CMouseResetFix;
	class CUpdater;

	namespace ArcDPS
	{
		class CArcApi;
	}

	///----------------------------------------------------------------------------------------------------
	/// CGameUi Class
	/// 	Adds the modals, the HUD and the main window of Guild Wars 2 to the UI context.
	///----------------------------------------------------------------------------------------------------
	class CGameUi
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CGameUi(
			const Core::Version_t&             aVersion,
			const char*                        aBuild,
			Engine::Graphics::RenderContext_t* aRenderContext,
			Engine::Graphics::CTextureLoader*  aTextureService,
			Engine::CDataLinkApi*              aDataLink,
			Engine::Input::CInputBindApi*      aInputBindApi,
			Engine::CLoader*                   aLoader,
			GW2::CConfigMgr*                   aConfigMgr,
			GW2::CLibraryMgr*                  aLibrary,
			GW2::ArcDPS::CArcApi*              aArcApi,
			GW2::CGameBindsApi*                aGameBindsApi,
			GW2::CMouseResetFix*               aMouseResetFix,
			GW2::CUpdater*                     aSelfUpdater,
			const std::filesystem::path&       aGameBindsDirectory,
			UI::CUiContext*                    aUiContext,
			Engine::Diagnostics::CProfiler*    aProfiler
		);

		///----------------------------------------------------------------------------------------------------
		/// GetAlerts:
		/// 	Returns the alerts component.
		///----------------------------------------------------------------------------------------------------
		UI::CAlerts* GetAlerts();

		///----------------------------------------------------------------------------------------------------
		/// GetQuickAccess:
		/// 	Returns the quick access component.
		///----------------------------------------------------------------------------------------------------
		UI::CQuickAccess* GetQuickAccess();

		private:
		UI::CGameScaling  Scaling;
		UI::CAlerts*      Alerts      = nullptr;
		UI::CQuickAccess* QuickAccess = nullptr;
	};
}
