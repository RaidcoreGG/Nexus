///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptNexusColors.h
/// Description  :  Nexus colors page of the options: colors outside the ImGui style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	class CNexusColors;

	///----------------------------------------------------------------------------------------------------
	/// COptNexusColorsPage Class
	///----------------------------------------------------------------------------------------------------
	class COptNexusColorsPage
	{
		public:
		COptNexusColorsPage(UI::CNexusColors* aColors);

		void Render();

		private:
		UI::CNexusColors* Colors = nullptr;
	};
}
