///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Options.h
/// Description  :  Contains the content of the options window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlSubWindow.h"
#include "OptAppearance.h"
#include "OptGeneral.h"
#include "OptNexusColors.h"
#include "OptQuickAccess.h"
#include "OptStyleEditor.h"
#include "OptStyleSession.h"

namespace Raidcore::UI
{
	class COptionsWindow : public UI::ISubWindow
	{
		public:
		COptionsWindow();
		void RenderContent() override;
		void RenderSubWindows() override;

		private:
		StyleSession_t      StyleSession{};

		COptGeneralPage     General{};
		COptQuickAccessPage QuickAccess{};
		COptAppearancePage  Appearance{ &StyleSession };
		COptStyleEditor     StyleEditor{ &StyleSession };
		COptNexusColorsPage NexusColors{};

		CPagedView          Pages{};
	};
}
