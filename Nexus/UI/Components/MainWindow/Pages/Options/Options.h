///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Options.h
/// Description  :  Contains the content of the options window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <memory>
#include <vector>

#include "UI/Controls/CtlPagedSection.h"
#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlPage.h"
#include "OptAppearance.h"
#include "OptGeneral.h"
#include "OptNexusColors.h"
#include "OptStyleEditor.h"
#include "OptStyleSession.h"

namespace Raidcore::GW2
{
	class CUpdater;
}

namespace Raidcore::UI
{
	class CEscapeClosing;
	class CFontManager;
	class CLocalization;
	class CMainWindow;
	class CScaling;
	class CUiContext;
	class CUiInput;
	class CExportStyleModal;
	class CImportStyleModal;
	class CStyleMgr;

	class COptionsPage : public UI::IPage
	{
		public:
		COptionsPage(
			GW2::CUpdater*       aSelfUpdater,
			UI::CUiContext*     aUiContext,
			UI::CMainWindow*    aMainWindow,
			UI::CLocalization*  aLanguage,
			UI::CScaling*       aScaling,
			UI::CUiInput*       aInput,
			UI::CEscapeClosing* aEscapeClosing,
			UI::CFontManager*   aFontManager,
			UI::CStyleMgr*       aStyle,
			UI::CExportStyleModal* aExportStyle,
			UI::CImportStyleModal* aImportStyle
		);
		void Render() override;

		///----------------------------------------------------------------------------------------------------
		/// AddSection:
		/// 	Adds pages after the Nexus options, e.g. the game options.
		///----------------------------------------------------------------------------------------------------
		void AddSection(std::unique_ptr<UI::IPagedSection> aSection);

		private:
		StyleSession_t      StyleSession;

		COptGeneralPage     General;
		COptAppearancePage  Appearance;
		COptStyleEditor     StyleEditor;
		COptNexusColorsPage NexusColors;

		CPagedView          Pages{};
		std::vector<std::unique_ptr<UI::IPagedSection>> Sections;
	};
}
