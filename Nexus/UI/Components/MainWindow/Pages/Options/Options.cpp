///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Options.cpp
/// Description  :  Contains the content of the options window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Options.h"

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "UI/Services/Style/StyleMgr.h"

namespace Raidcore::UI
{
	static void RenderScrollPage(const std::function<void()>& aContent)
	{
		if (ImGui::BeginChild("Content", ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();
	}

	COptionsPage::COptionsPage(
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
	)
		: StyleSession{ .Style = aStyle, .ExportStyle = aExportStyle, .ImportStyle = aImportStyle }
		, General(aSelfUpdater, aLanguage, aScaling, aInput, aEscapeClosing, aMainWindow)
		, Appearance(&this->StyleSession, aUiContext, aMainWindow, aFontManager)
		, StyleEditor(&this->StyleSession)
		, NexusColors(&aStyle->NexusColors)
	{
		this->Title     = Lang::Nav::Options;
		this->IconGlyph = ICON_FA_GEAR;

		this->Pages.AddPage(ICON_FA_SLIDERS,         Lang::Options::General,     [this]() { RenderScrollPage([this]() { this->General.Render(); }); });
		this->Pages.AddPage(ICON_FA_PALETTE,         Lang::Options::Appearance,  [this]() { this->Appearance.Render(); });

		this->Pages.AddHeader(Lang::Options::StyleEditor::Title);
		this->Pages.AddPage(ICON_FA_RULER_COMBINED,  Lang::Options::StyleEditor::Sizes,     [this]() { this->StyleEditor.RenderSizes(); });
		this->Pages.AddPage(ICON_FA_PAINTBRUSH,      Lang::Options::StyleEditor::Colors,    [this]() { this->StyleEditor.RenderColors(); });
		this->Pages.AddPage(ICON_FA_BEZIER_CURVE,    Lang::Options::StyleEditor::Rendering, [this]() { this->StyleEditor.RenderRendering(); });
		this->Pages.AddPage(ICON_FA_SWATCHBOOK,      Lang::Options::NexusColors::Title,     [this]() { RenderScrollPage([this]() { this->NexusColors.Render(); }); });
	}

	void COptionsPage::AddSection(std::unique_ptr<UI::IPagedSection> aSection)
	{
		aSection->AddPages(this->Pages);
		this->Sections.push_back(std::move(aSection));
	}

	void COptionsPage::Render()
	{
		this->Pages.Render();
	}
}
