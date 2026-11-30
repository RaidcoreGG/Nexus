///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlBadge.cpp
/// Description  :  Pill badge matching the raidcore.gg badge style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlBadge.h"

#include <string>

#include "imgui/imgui.h"

#include "CtlPalette.h"

namespace Raidcore::UI
{
	/* Mirrors site.badges.css. */
	constexpr float BADGE_FILL_ALPHA = 0.3f;

	static ImU32 ToColor(uint32_t aRGB, float aAlpha = 1.f)
	{
		return ImGui::ColorConvertFloat4ToU32(PaletteColor(aRGB, aAlpha));
	}

	static std::string MakeLabel(const char* aIcon, const char* aLabel)
	{
		return aIcon ? std::string(aIcon) + " " + aLabel : std::string(aLabel);
	}

	/* Text is drawn at the font's own size, a scaled bitmap font blurs. */
	static ImVec2 Measure(const std::string& aLabel, ImVec2& aOutPadding)
	{
		ImVec2 textSize = ImGui::CalcTextSize(aLabel.c_str());
		aOutPadding     = ImVec2(ImGui::GetFontSize() * 0.55f, ImGui::GetFontSize() * 0.1f);

		return ImVec2(textSize.x + aOutPadding.x * 2, textSize.y + aOutPadding.y * 2);
	}

	ImVec2 CalcBadgeSize(const char* aIcon, const char* aLabel)
	{
		ImVec2 padding;
		return Measure(MakeLabel(aIcon, aLabel), padding);
	}

	void DrawBadge(ImVec2 aMin, ImVec2 aMax, const char* aIcon, const char* aLabel, EBadgeStyle aStyle, uint32_t aColor)
	{
		ImU32 text;
		ImU32 fill;
		ImU32 border;

		uint32_t color = 0;

		switch (aStyle)
		{
			case EBadgeStyle::Important: { color = RC_IMPORTANT; break; }
			case EBadgeStyle::Warning:   { color = RC_WARNING;   break; }
			case EBadgeStyle::Error:     { color = RC_ERROR;     break; }
			case EBadgeStyle::Success:   { color = RC_SUCCESS;   break; }
			case EBadgeStyle::Custom:    { color = aColor;       break; }
			default: break;
		}

		if (aStyle == EBadgeStyle::Neutral)
		{
			text   = ToColor(RC_TEXT_MUTED);
			fill   = ToColor(RC_BG_CONTENT, RC_BG_CONTENT_A);
			border = ToColor(RC_DARKGREY);
		}
		else
		{
			text   = ToColor(color);
			fill   = ToColor(color, BADGE_FILL_ALPHA);
			border = ToColor(color);
		}

		std::string label = MakeLabel(aIcon, aLabel);

		ImVec2 padding;
		Measure(label, padding);

		float height = aMax.y - aMin.y;
		float textY  = aMin.y + (height - ImGui::GetTextLineHeight()) / 2;

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(aMin, aMax, fill, height / 2);
		drawList->AddRect(aMin, aMax, border, height / 2, ImDrawCornerFlags_All, 1.0f);

		drawList->PushClipRect(aMin, ImVec2(aMax.x - padding.x / 2, aMax.y), true);
		drawList->AddText(ImVec2(aMin.x + padding.x, textY), text, label.c_str());
		drawList->PopClipRect();
	}

	void Badge(const char* aIcon, const char* aLabel, EBadgeStyle aStyle, uint32_t aColor)
	{
		ImVec2 padding;
		ImVec2 size = Measure(MakeLabel(aIcon, aLabel), padding);
		ImVec2 pos  = ImGui::GetCursorScreenPos();

		DrawBadge(pos, ImVec2(pos.x + size.x, pos.y + size.y), aIcon, aLabel, aStyle, aColor);

		ImGui::Dummy(size);
	}
}
