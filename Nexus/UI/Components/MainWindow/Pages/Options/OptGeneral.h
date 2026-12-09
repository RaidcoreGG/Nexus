///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptGeneral.h
/// Description  :  General page of the options: language and UI behaviour.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::GW2
{
	class CUpdater;
}

namespace Raidcore::UI
{
	class CEscapeClosing;
	class CLocalization;
	class CMainWindow;
	class CScaling;
	class CUiInput;

	///----------------------------------------------------------------------------------------------------
	/// COptGeneralPage Class
	///----------------------------------------------------------------------------------------------------
	class COptGeneralPage
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		COptGeneralPage(
			GW2::CUpdater*       aSelfUpdater,
			UI::CLocalization*  aLanguage,
			UI::CScaling*       aScaling,
			UI::CUiInput*       aInput,
			UI::CEscapeClosing* aEscapeClosing,
			UI::CMainWindow*    aMainWindow
		);

		void Render();

		private:
		GW2::CUpdater*       SelfUpdater   = nullptr;
		UI::CLocalization*  Language      = nullptr;
		UI::CScaling*       Scaling       = nullptr;
		UI::CUiInput*       Input         = nullptr;
		UI::CEscapeClosing* EscapeClosing = nullptr;
		UI::CMainWindow*    MainWindow    = nullptr;

		void RenderLanguage();
		void RenderModifiers();
	};
}
