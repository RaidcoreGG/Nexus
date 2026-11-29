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

namespace Raidcore::UI
{
	/* Mirrors site.badges.css and the --rc-* tokens of site.base.css. */
	constexpr float    BADGE_FILL_ALPHA  = 0.3f;
	constexpr uint32_t RC_IMPORTANT      = 0x8855EE;
	constexpr uint32_t RC_WARNING        = 0xCC8800;
	constexpr uint32_t RC_ERROR          = 0xAA0000;
	constexpr uint32_t RC_SUCCESS        = 0x55AA66;
	constexpr uint32_t RC_TEXT_MUTED     = 0xA7B0B6;
	constexpr uint32_t RC_BG_CONTENT     = 0x101010;
	constexpr float    RC_BG_CONTENT_A   = 0x88 / 255.f;
	constexpr uint32_t RC_DARKGREY       = 0x555555;

	static ImU32 ToColor(uint32_t aRGB, float aAlpha = 1.f)
	{
		return ImGui::ColorConvertFloat4ToU32(ImVec4(
			((aRGB >> 16) & 0xFF) / 255.f,
			((aRGB >>  8) & 0xFF) / 255.f,
			( aRGB        & 0xFF) / 255.f,
			aAlpha
		));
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

	void Badge(const char* aIcon, const char* aLabel, EBadgeStyle aStyle, uint32_t aColor)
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
		ImVec2 size     = Measure(label, padding);
		ImVec2 pos      = ImGui::GetCursorScreenPos();
		ImVec2 end      = ImVec2(pos.x + size.x, pos.y + size.y);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(pos, end, fill, size.y / 2);
		drawList->AddRect(pos, end, border, size.y / 2, ImDrawCornerFlags_All, 1.0f);
		drawList->AddText(ImVec2(pos.x + padding.x, pos.y + padding.y), text, label.c_str());

		ImGui::Dummy(size);
	}
}
