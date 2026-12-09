///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptNexusColors.cpp
/// Description  :  Nexus colors page of the options: colors outside the ImGui style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptNexusColors.h"

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "UI/Services/Localization/LoclText.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	COptNexusColorsPage::COptNexusColorsPage(UI::CNexusColors* aColors)
	{
		this->Colors = aColors;
	}

	void COptNexusColorsPage::Render()
	{

		ImGui::Spacing();
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextWrapped("%s", Lang::Options::NexusColors::Hint.Text());
		ImGui::PopStyleColor();
		ImGui::Spacing();

		CSettingColumns columns({ { nullptr, ImGui::GetFontSize() * 16.f }, { nullptr, ImGui::GetFrameHeight() } });
		columns.RenderTitles();

		for (size_t i = 0; i < static_cast<size_t>(ENexusColor::COUNT); i++)
		{
			ENexusColor color = static_cast<ENexusColor>(i);

			ImGui::PushID(static_cast<int>(i));
			columns.BeginRow(CNexusColors::GetName(color).Text());

			columns.Column(0);
			ImVec4 value = this->Colors->Get(color);
			if (ImGui::ColorEdit4("##Color", (float*)&value, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreviewHalf))
			{
				this->Colors->Set(color, value);
			}

			if (!this->Colors->IsDefault(color))
			{
				columns.Column(1);
				if (GlyphButton(ICON_FA_ROTATE_LEFT, Lang::Options::NexusColors::Reset.Text()))
				{
					this->Colors->Reset(color);
				}
			}

			columns.EndRow();
			ImGui::PopID();
		}
	}
}
