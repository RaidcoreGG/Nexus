///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptStyleEditor.cpp
/// Description  :  Style editor pages of the options: sizes, colors and rendering of the ImGui style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptStyleEditor.h"

#include <algorithm>

#include "UI/Services/Localization/LoclText.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	COptStyleEditor::COptStyleEditor(StyleSession_t* aSession)
		: Session(aSession)
	{
	}

	void COptStyleEditor::SliderRow(const char* aName, float* aValue, float aMin, float aMax, const char* aFormat)
	{
		BeginSetting(aName);
		if (ImGui::SliderFloat("##Value", aValue, aMin, aMax, aFormat))
		{
			*aValue = std::clamp(*aValue, aMin, aMax);
			this->Session->HasUnsaved = true;
		}
		EndSetting();
	}

	void COptStyleEditor::SliderRow2(const char* aName, ImVec2* aValue, float aMin, float aMax, const char* aFormat, const char* aHint)
	{
		BeginSetting(aName, aHint);
		if (ImGui::SliderFloat2("##Value", (float*)aValue, aMin, aMax, aFormat))
		{
			aValue->x = std::clamp(aValue->x, aMin, aMax);
			aValue->y = std::clamp(aValue->y, aMin, aMax);
			this->Session->HasUnsaved = true;
		}
		EndSetting();
	}

	void COptStyleEditor::RenderSizes()
	{
		RenderStylePage(*this->Session, [this]()
		{
			ImGuiStyle& style = ImGui::GetStyle();

			SectionHeader(Lang::Options::StyleEditor::Main.Text());
			this->SliderRow2("WindowPadding",     &style.WindowPadding,     0.0f, 20.0f);
			this->SliderRow2("FramePadding",      &style.FramePadding,      0.0f, 20.0f);
			this->SliderRow2("CellPadding",       &style.CellPadding,       0.0f, 20.0f);
			this->SliderRow2("ItemSpacing",       &style.ItemSpacing,       0.0f, 20.0f);
			this->SliderRow2("ItemInnerSpacing",  &style.ItemInnerSpacing,  0.0f, 20.0f);
			this->SliderRow2("TouchExtraPadding", &style.TouchExtraPadding, 0.0f, 10.0f);
			this->SliderRow ("IndentSpacing",     &style.IndentSpacing,     0.0f, 30.0f);
			this->SliderRow ("ScrollbarSize",     &style.ScrollbarSize,     1.0f, 20.0f);
			this->SliderRow ("GrabMinSize",       &style.GrabMinSize,       1.0f, 20.0f);

			SectionHeader(Lang::Options::StyleEditor::Borders.Text());
			this->SliderRow("WindowBorderSize", &style.WindowBorderSize, 0.0f, 1.0f);
			this->SliderRow("ChildBorderSize",  &style.ChildBorderSize,  0.0f, 1.0f);
			this->SliderRow("PopupBorderSize",  &style.PopupBorderSize,  0.0f, 1.0f);
			this->SliderRow("FrameBorderSize",  &style.FrameBorderSize,  0.0f, 1.0f);
			this->SliderRow("TabBorderSize",    &style.TabBorderSize,    0.0f, 1.0f);

			SectionHeader(Lang::Options::StyleEditor::Rounding.Text());
			this->SliderRow("WindowRounding",    &style.WindowRounding,    0.0f, 12.0f);
			this->SliderRow("ChildRounding",     &style.ChildRounding,     0.0f, 12.0f);
			this->SliderRow("FrameRounding",     &style.FrameRounding,     0.0f, 12.0f);
			this->SliderRow("PopupRounding",     &style.PopupRounding,     0.0f, 12.0f);
			this->SliderRow("ScrollbarRounding", &style.ScrollbarRounding, 0.0f, 12.0f);
			this->SliderRow("GrabRounding",      &style.GrabRounding,      0.0f, 12.0f);
			this->SliderRow("LogSliderDeadzone", &style.LogSliderDeadzone, 0.0f, 12.0f);
			this->SliderRow("TabRounding",       &style.TabRounding,       0.0f, 12.0f);

			SectionHeader(Lang::Options::StyleEditor::Alignment.Text());
			this->SliderRow2("WindowTitleAlign", &style.WindowTitleAlign, 0.0f, 1.0f, "%.2f");

			int menuButtonPosition = style.WindowMenuButtonPosition + 1;
			const char* menuButtonPositions[] = { Lang::Options::StyleEditor::None.Text(), Lang::Options::StyleEditor::Left.Text(), Lang::Options::StyleEditor::Right.Text() };
			BeginSetting("WindowMenuButtonPosition");
			if (ImGui::Combo("##Value", &menuButtonPosition, menuButtonPositions, IM_ARRAYSIZE(menuButtonPositions)))
			{
				style.WindowMenuButtonPosition = menuButtonPosition - 1;
				this->Session->HasUnsaved = true;
			}
			EndSetting();

			const char* colorButtonPositions[] = { Lang::Options::StyleEditor::Left.Text(), Lang::Options::StyleEditor::Right.Text() };
			BeginSetting("ColorButtonPosition");
			if (ImGui::Combo("##Value", (int*)&style.ColorButtonPosition, colorButtonPositions, IM_ARRAYSIZE(colorButtonPositions)))
			{
				this->Session->HasUnsaved = true;
			}
			EndSetting();

			this->SliderRow2("ButtonTextAlign",        &style.ButtonTextAlign,        0.0f, 1.0f,  "%.2f", Lang::Options::StyleEditor::ButtonAlignHint.Text());
			this->SliderRow2("SelectableTextAlign",    &style.SelectableTextAlign,    0.0f, 1.0f,  "%.2f", Lang::Options::StyleEditor::SelectableAlignHint.Text());
			this->SliderRow2("DisplaySafeAreaPadding", &style.DisplaySafeAreaPadding, 0.0f, 30.0f, "%.0f", Lang::Options::StyleEditor::SafeAreaHint.Text());
		});
	}

	void COptStyleEditor::RenderColors()
	{
		RenderStylePage(*this->Session, [this]()
		{
			ImGuiStyle& style = ImGui::GetStyle();

			ImGui::Spacing();
			this->ColorFilter.Draw(Lang::Options::StyleEditor::FilterColors.Text(), ImGui::GetFontSize() * 16);
			ImGui::Spacing();

			for (int i = 0; i < ImGuiCol_COUNT; i++)
			{
				const char* name = ImGui::GetStyleColorName(i);
				if (!this->ColorFilter.PassFilter(name)) { continue; }

				ImGui::PushID(i);
				BeginSetting(name);
				if (ImGui::ColorEdit4("##Color", (float*)&style.Colors[i], ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreviewHalf))
				{
					this->Session->HasUnsaved = true;
				}
				EndSetting();
				ImGui::PopID();
			}
		});
	}

	void COptStyleEditor::RenderRendering()
	{
		RenderStylePage(*this->Session, [this]()
		{
			ImGuiStyle& style = ImGui::GetStyle();

			ImGui::Spacing();

			this->Session->HasUnsaved |= SettingToggle(Lang::Options::StyleEditor::AaLines.Text(),    Lang::Options::StyleEditor::AaLinesHint.Text(),    &style.AntiAliasedLines);
			this->Session->HasUnsaved |= SettingToggle(Lang::Options::StyleEditor::AaLinesTex.Text(), Lang::Options::StyleEditor::AaLinesTexHint.Text(), &style.AntiAliasedLinesUseTex);
			this->Session->HasUnsaved |= SettingToggle(Lang::Options::StyleEditor::AaFill.Text(),     nullptr,                                          &style.AntiAliasedFill);

			BeginSetting(Lang::Options::StyleEditor::CurveTolerance.Text());
			if (ImGui::DragFloat("##CurveTolerance", &style.CurveTessellationTol, 0.02f, 0.10f, 10.0f, "%.2f"))
			{
				style.CurveTessellationTol = (std::max)(style.CurveTessellationTol, 0.10f);
				this->Session->HasUnsaved = true;
			}
			EndSetting();

			BeginSetting(Lang::Options::StyleEditor::CircleError.Text(), Lang::Options::StyleEditor::CircleErrorHint.Text());
			if (ImGui::DragFloat("##CircleError", &style.CircleSegmentMaxError, 0.01f, 0.10f, 10.0f, "%.2f"))
			{
				this->Session->HasUnsaved = true;
			}

			/* Preview of the tessellation while dragging. */
			if (ImGui::IsItemActive())
			{
				ImGui::SetNextWindowPos(ImGui::GetCursorScreenPos());
				ImGui::BeginTooltip();
				ImVec2 p = ImGui::GetCursorScreenPos();
				ImDrawList* drawList = ImGui::GetWindowDrawList();
				float radMin = ImGui::GetFontSize() * 0.5f;
				float radMax = ImGui::GetFontSize() * 4.f;
				float offX   = radMin;
				for (int n = 0; n < 7; n++)
				{
					const float rad = radMin + (radMax - radMin) * (float)n / 6.0f;
					drawList->AddCircle(ImVec2(p.x + offX + rad, p.y + radMax), rad, ImGui::GetColorU32(ImGuiCol_Text), 0);
					offX += radMin + rad * 2.0f;
				}
				ImGui::Dummy(ImVec2(offX, radMax * 2.0f));
				ImGui::EndTooltip();
			}
			EndSetting();

			/* No zero: a fully transparent UI cannot be found again to undo it. */
			BeginSetting(Lang::Options::StyleEditor::GlobalAlpha.Text());
			if (ImGui::DragFloat("##GlobalAlpha", &style.Alpha, 0.005f, 0.20f, 1.0f, "%.2f"))
			{
				this->Session->HasUnsaved = true;
			}
			EndSetting();
		});
	}
}
