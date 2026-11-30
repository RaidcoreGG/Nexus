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
	///----------------------------------------------------------------------------------------------------
	/// COptAppearancePage Class
	///----------------------------------------------------------------------------------------------------
	class COptAppearancePage
	{
		public:
		COptAppearancePage(StyleSession_t* aSession);

		void Render();

		private:
		StyleSession_t*                    Session;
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
