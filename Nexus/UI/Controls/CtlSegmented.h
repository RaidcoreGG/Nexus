///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSegmented.h
/// Description  :  Row of mutually exclusive options.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// Segmented:
	/// 	Renders aCount options side by side in one frame of the next item width, the selected one in the
	/// 	active button color. Uses the frame colors and rounding of the style. Returns true when changed.
	///----------------------------------------------------------------------------------------------------
	bool Segmented(const char* aId, const char* const* aLabels, int aCount, int* aValue);
}
