///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSideNav.h
/// Description  :  Side navigation entries.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// SelectionFrame:
	/// 	Draws the background of a selectable entry: header colors and frame rounding of the style,
	/// 	nothing when neither active nor hovered.
	///----------------------------------------------------------------------------------------------------
	void SelectionFrame(ImVec2 aMin, ImVec2 aMax, bool aIsActive, bool aIsHovered);

	///----------------------------------------------------------------------------------------------------
	/// SideNavItem:
	/// 	Renders a full width navigation entry with a glyph (ICON_FA_*, may be nullptr) and a label.
	/// 	Uses the header colors and frame rounding of the style. Returns true when clicked.
	///----------------------------------------------------------------------------------------------------
	bool SideNavItem(const char* aGlyph, const char* aLabel, bool aIsActive);

	///----------------------------------------------------------------------------------------------------
	/// SideNavIcon:
	/// 	Renders a square navigation entry of aSize showing only a glyph, with a tooltip.
	/// 	The glyph is drawn with the current font. Returns true when clicked.
	///----------------------------------------------------------------------------------------------------
	bool SideNavIcon(const char* aId, const char* aGlyph, const char* aTooltip, bool aIsActive, float aSize);

	///----------------------------------------------------------------------------------------------------
	/// SideNavHeader:
	/// 	Renders a dimmed heading between navigation entries.
	///----------------------------------------------------------------------------------------------------
	void SideNavHeader(const char* aText);
}
