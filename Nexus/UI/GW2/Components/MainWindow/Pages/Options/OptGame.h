///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptGame.h
/// Description  :  Guild Wars 2 section of the options: the hidden cursor fixes.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "UI/Controls/CtlPagedSection.h"
#include "OptQuickAccess.h"

namespace Raidcore::Engine::Graphics
{
	struct RenderContext_t;
}

namespace Raidcore::GW2
{
	class CMouseResetFix;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// COptGameSection Class
	///----------------------------------------------------------------------------------------------------
	class COptGameSection : public UI::IPagedSection
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		COptGameSection(
			Engine::Graphics::RenderContext_t* aRenderContext,
			GW2::CMouseResetFix*               aMouseResetFix,
			UI::CQuickAccess*                  aQuickAccess
		);

		///----------------------------------------------------------------------------------------------------
		/// AddPages:
		/// 	Adds the Guild Wars 2 header with its general and QuickAccess pages.
		///----------------------------------------------------------------------------------------------------
		void AddPages(CPagedView& aPages) override;

		private:
		GW2::CMouseResetFix* MouseResetFix = nullptr;
		COptQuickAccessPage  QuickAccess;

		void Render();
	};
}
