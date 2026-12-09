///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptQuickAccess.h
/// Description  :  Quick Access page of the options: placement, visibility and hidden shortcuts.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::Engine::Graphics
{
	struct RenderContext_t;
}

namespace Raidcore::UI
{
	class CQuickAccess;

	///----------------------------------------------------------------------------------------------------
	/// COptQuickAccessPage Class
	///----------------------------------------------------------------------------------------------------
	class COptQuickAccessPage
	{
		public:
		COptQuickAccessPage(Engine::Graphics::RenderContext_t* aRenderContext, UI::CQuickAccess* aQuickAccess);

		void Render();

		private:
		Engine::Graphics::RenderContext_t* RenderContext = nullptr;
		UI::CQuickAccess*                  QuickAccess   = nullptr;

		void RenderPlacement();
		void RenderHiddenShortcuts();
	};
}
