///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlBanner.h
/// Description  :  Full width strip with a gradient and linked text.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// Banner:
	/// 	Renders a strip of aWidth with a horizontal gradient from aFrom to aTo, rounded by the style's frame
	/// 	rounding. The alpha of the strip is the average of both colors. The text wraps and may contain
	/// 	[label](url) links; it uses the style's text color and the banner text outline.
	/// 	With aOutDismissed a close button is shown, which sets it to true.
	/// 	Returns the url of a clicked link, else empty.
	///----------------------------------------------------------------------------------------------------
	std::string Banner(const char* aId, const char* aText, float aWidth, ImU32 aFrom, ImU32 aTo, bool* aOutDismissed = nullptr);
}
