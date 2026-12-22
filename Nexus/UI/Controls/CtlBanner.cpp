///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlBanner.cpp
/// Description  :  Full width strip with a gradient and linked text.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlBanner.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui_internal.h"

#include "CtlGlyphButton.h"
#include "CtlLinkText.h"
#include "CtlPalette.h"

namespace Raidcore::UI
{
	std::string Banner(const char* aId, const char* aText, float aWidth, ImU32 aFrom, ImU32 aTo, bool* aOutDismissed)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		ImVec2 padding   = ImVec2(style.FramePadding.x * 2.f, style.FramePadding.y * 2.f);
		float  closeSize = aOutDismissed ? ImGui::GetFrameHeight() : 0.f;
		float  textWidth = aWidth - padding.x * 2.f - (aOutDismissed ? closeSize + style.ItemSpacing.x : 0.f);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		ImVec2      min      = ImGui::GetCursorScreenPos();

		ImGui::PushID(aId);

		/* Content first on the upper channel, the background needs its height. */
		drawList->ChannelsSplit(2);
		drawList->ChannelsSetCurrent(1);

		ImGui::SetCursorScreenPos(ImVec2(min.x + padding.x, min.y + padding.y));
		std::string clicked = LinkTextWrapped(aText, textWidth, ImGui::GetColorU32(ImGuiCol_Text), ImGui::GetColorU32(GetNexusColor(ENexusColor::TextOutline)));

		float  height = (std::max)(ImGui::GetItemRectSize().y, closeSize) + padding.y * 2.f;
		ImVec2 max    = ImVec2(min.x + aWidth, min.y + height);

		if (aOutDismissed)
		{
			ImGui::SetCursorScreenPos(ImVec2(max.x - padding.x - closeSize, min.y + (height - closeSize) / 2.f));
			if (GlyphButton(ICON_FA_XMARK))
			{
				*aOutDismissed = true;
			}
		}

		drawList->ChannelsSetCurrent(0);

		int alpha = (((aFrom >> IM_COL32_A_SHIFT) & 0xFF) + ((aTo >> IM_COL32_A_SHIFT) & 0xFF)) / 2;

		/* A white fill shaded afterwards, ImGui 1.80 has no rounded gradient rect. */
		int vtxStart = drawList->VtxBuffer.Size;
		drawList->AddRectFilled(min, max, IM_COL32(255, 255, 255, alpha), style.FrameRounding);
		ImGui::ShadeVertsLinearColorGradientKeepAlpha(drawList, vtxStart, drawList->VtxBuffer.Size, min, ImVec2(max.x, min.y), aFrom, aTo);

		drawList->ChannelsMerge();

		ImGui::SetCursorScreenPos(min);
		ImGui::Dummy(ImVec2(aWidth, height));

		ImGui::PopID();

		return clicked;
	}
}
