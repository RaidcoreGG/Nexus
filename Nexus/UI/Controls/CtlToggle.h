///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlToggle.h
/// Description  :  On/off switch.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// Toggle:
	/// 	Renders an on/off switch of frame height in the user's Nexus switch colors; corners follow the
	/// 	frame and grab rounding of the style.
	/// 	Returns true when the value changed.
	///----------------------------------------------------------------------------------------------------
	bool Toggle(const char* aId, bool* aValue);

	///----------------------------------------------------------------------------------------------------
	/// CalcToggleWidth:
	/// 	Returns the width Toggle takes.
	///----------------------------------------------------------------------------------------------------
	float CalcToggleWidth();
}
