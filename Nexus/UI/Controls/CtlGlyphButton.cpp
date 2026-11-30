///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlGlyphButton.cpp
/// Description  :  Frameless button showing a Font Awesome glyph.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlGlyphButton.h"

#include <cmath>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	static void DrawGlyph(ImDrawList* aDrawList, ImVec2 aCenter, ImU32 aColor, const char* aGlyph, float aAngle)
	{
		ImVec2 glyphSize = ImGui::CalcTextSize(aGlyph);
		int    vtxStart  = aDrawList->VtxBuffer.Size;

		aDrawList->AddText(ImVec2(aCenter.x - glyphSize.x / 2.f, aCenter.y - glyphSize.y / 2.f), aColor, aGlyph);

		if (aAngle == 0.f) { return; }

		float s = sinf(aAngle);
		float c = cosf(aAngle);

		for (int i = vtxStart; i < aDrawList->VtxBuffer.Size; i++)
		{
			ImVec2& pos = aDrawList->VtxBuffer[i].pos;
			ImVec2  rel = ImVec2(pos.x - aCenter.x, pos.y - aCenter.y);
			pos = ImVec2(aCenter.x + rel.x * c - rel.y * s, aCenter.y + rel.x * s + rel.y * c);
		}
	}

	bool GlyphButton(const char* aGlyph, const char* aTooltip, bool aIsActive, float aAngle)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float  size = ImGui::GetFrameHeight();
		ImVec2 pos  = ImGui::GetCursorScreenPos();
		ImVec2 max  = ImVec2(pos.x + size, pos.y + size);

		bool isClicked = ImGui::InvisibleButton(aGlyph, ImVec2(size, size));
		bool isHovered = ImGui::IsItemHovered();
		bool isHeld    = ImGui::IsItemActive();

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		if (isHeld || isHovered)
		{
			drawList->AddRectFilled(pos, max, ImGui::GetColorU32(isHeld ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered), style.FrameRounding);
		}

		ImGuiCol glyphCol = aIsActive ? ImGuiCol_CheckMark : (isHovered ? ImGuiCol_Text : ImGuiCol_TextDisabled);

		DrawGlyph(drawList, ImVec2(pos.x + size / 2.f, pos.y + size / 2.f), ImGui::GetColorU32(glyphCol), aGlyph, aAngle);

		if (aTooltip && isHovered)
		{
			ImGui::SetTooltip("%s", aTooltip);
		}

		return isClicked;
	}
}
