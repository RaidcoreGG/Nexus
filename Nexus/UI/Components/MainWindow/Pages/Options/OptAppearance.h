///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptAppearance.h
/// Description  :  Appearance page of the options: font, background blur and style presets.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <vector>

#include "OptStyleSession.h"

namespace Raidcore::UI
{
	class CFontManager;
	class CMainWindow;
	class CUiContext;

	///----------------------------------------------------------------------------------------------------
	/// COptAppearancePage Class
	///----------------------------------------------------------------------------------------------------
	class COptAppearancePage
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	aUiContext reloads the fonts when another font file is chosen.
		///----------------------------------------------------------------------------------------------------
		COptAppearancePage(StyleSession_t* aSession, UI::CUiContext* aUiContext, UI::CMainWindow* aMainWindow, UI::CFontManager* aFontManager);

		void Render();

		private:
		StyleSession_t*                    Session;
		UI::CUiContext*                    UiContext   = nullptr;
		UI::CMainWindow*                   MainWindow  = nullptr;
		UI::CFontManager*                  FontManager = nullptr;
		std::vector<std::filesystem::path> Fonts;
		std::vector<std::filesystem::path> Styles;
		long long                          FontsPolled  = 0;
		long long                          StylesPolled = 0;

		void RenderFont();
		void RenderPresets();
		void RenderStyleFiles();

		void PopulateFonts();
		void PopulateStyles();
	};
}
