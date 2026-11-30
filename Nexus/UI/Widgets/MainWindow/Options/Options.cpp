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

#include "Host/GW2/Context.h"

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

	COptionsWindow::COptionsWindow()
	{
		this->Name        = "Options";
		this->DisplayName = Lang::Nav::Options;
		this->IconGlyph   = ICON_FA_GEAR;
		this->IsHost      = true;

		this->Pages.AddPage(ICON_FA_SLIDERS,         Lang::Options::General,     [this]() { RenderScrollPage([this]() { this->General.Render(); }); });
		this->Pages.AddPage(ICON_FA_TABLE_CELLS,     Lang::Options::QuickAccess, [this]() { RenderScrollPage([this]() { this->QuickAccess.Render(); }); });
		this->Pages.AddPage(ICON_FA_PALETTE,         Lang::Options::Appearance,  [this]() { this->Appearance.Render(); });

		this->Pages.AddHeader(Lang::Options::StyleEditor::Title);
		this->Pages.AddPage(ICON_FA_RULER_COMBINED,  Lang::Options::StyleEditor::Sizes,     [this]() { this->StyleEditor.RenderSizes(); });
		this->Pages.AddPage(ICON_FA_PAINTBRUSH,      Lang::Options::StyleEditor::Colors,    [this]() { this->StyleEditor.RenderColors(); });
		this->Pages.AddPage(ICON_FA_BEZIER_CURVE,    Lang::Options::StyleEditor::Rendering, [this]() { this->StyleEditor.RenderRendering(); });
		this->Pages.AddPage(ICON_FA_SWATCHBOOK,      Lang::Options::NexusColors::Title,     [this]() { RenderScrollPage([this]() { this->NexusColors.Render(); }); });

		this->Invalidate();
	}

	void COptionsWindow::RenderContent()
	{
		if (this->IsInvalid)
		{
			static GW2::CContext* ctx = GW2::CContext::GetContext();
			static UI::CUiContext* uictx = ctx->GetUIContext();
			static UI::CEscapeClosing* escclose = uictx->GetEscapeClosingService();

			escclose->Deregister(this->GetVisibleStatePtr());
			escclose->Register(this->GetNameID().c_str(), this->GetVisibleStatePtr());

			this->IsInvalid = false;
		}

		this->Pages.Render();
	}

	void COptionsWindow::RenderSubWindows()
	{
		this->StyleSession.ExportModal.Render();

		if (this->StyleSession.ImportModal.Render() && this->StyleSession.ImportModal.GetResult() == UI::EModalResult::OK)
		{
			this->StyleSession.HasUnsaved = true;
		}
	}
}
