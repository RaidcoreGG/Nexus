///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlBadge.h
/// Description  :  Pill badge matching the raidcore.gg badge style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// EBadgeStyle Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EBadgeStyle
	{
		Neutral,
		Important,
		Warning,
		Error,
		Success,
		Custom
	};

	///----------------------------------------------------------------------------------------------------
	/// Badge:
	/// 	Renders a badge as an item, so IsItemHovered and IsItemClicked apply to it.
	/// 	aIcon may be nullptr. aColor is 0xRRGGBB and only used with EBadgeStyle::Custom.
	///----------------------------------------------------------------------------------------------------
	void Badge(const char* aIcon, const char* aLabel, EBadgeStyle aStyle, uint32_t aColor = 0);

	///----------------------------------------------------------------------------------------------------
	/// DrawBadge:
	/// 	Draws a badge into the given rect without adding an item, for rows that own the interaction.
	/// 	The label is clipped to the rect.
	///----------------------------------------------------------------------------------------------------
	void DrawBadge(ImVec2 aMin, ImVec2 aMax, const char* aIcon, const char* aLabel, EBadgeStyle aStyle, uint32_t aColor = 0);

	///----------------------------------------------------------------------------------------------------
	/// CalcBadgeSize:
	/// 	Returns the size Badge would take with the same icon and label.
	///----------------------------------------------------------------------------------------------------
	ImVec2 CalcBadgeSize(const char* aIcon, const char* aLabel);
}
