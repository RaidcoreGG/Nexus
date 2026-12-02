///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlLinkText.h
/// Description  :  Wrapped text with inline links.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// LinkTextWrapped:
	/// 	Renders text wrapped at aWrapWidth, with inline links written as [label](url).
	/// 	Links are underlined and show their url on hover. Returns the url of a clicked link, else empty.
	/// 	The caller decides whether to open it. A non-zero aOutlineColor draws a 1px outline around the text.
	///----------------------------------------------------------------------------------------------------
	std::string LinkTextWrapped(const char* aText, float aWrapWidth, ImU32 aColor, ImU32 aOutlineColor = 0);
}
