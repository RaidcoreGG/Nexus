///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlGlyphButton.h
/// Description  :  Frameless button showing a Font Awesome glyph.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// GlyphButton:
	/// 	Renders a square, frameless button of frame height with a glyph (ICON_FA_*) centered in it.
	/// 	Hover and press use the button colors and frame rounding of the style, an active glyph the check
	/// 	mark color.
	/// 	The glyph is the id, push an id around repeated glyphs. aAngle rotates the glyph (radians,
	/// 	clockwise). Returns true when clicked.
	///----------------------------------------------------------------------------------------------------
	bool GlyphButton(const char* aGlyph, const char* aTooltip = nullptr, bool aIsActive = false, float aAngle = 0.f);
}
