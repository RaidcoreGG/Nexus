///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptQuickAccess.h
/// Description  :  Quick Access page of the options: placement, visibility and hidden shortcuts.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// COptQuickAccessPage Class
	///----------------------------------------------------------------------------------------------------
	class COptQuickAccessPage
	{
		public:
		void Render();

		private:
		void RenderPlacement();
		void RenderHiddenShortcuts();
	};
}
