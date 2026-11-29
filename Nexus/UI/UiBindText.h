///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiBindText.h
/// Description  :  Display text of InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "Engine/Inputs/InputBinds/IbBind.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IBToString:
	/// 	Helper function to get the display string of a Bind_t.
	///----------------------------------------------------------------------------------------------------
	std::string IBToString(const Engine::Input::Bind_t& aInputBind, bool aPadded = false);
}
