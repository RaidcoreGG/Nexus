///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RenderGuard.h
/// Description  :  Calls addon render callbacks guarded and unwinds the ImGui state a crash left open.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "UI/Services/Render/RenderMgr.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// GuardRender:
	/// 	Calls aCallback guarded and logs a crash as aName on aChannel. Inside an ImGui frame, it then
	/// 	closes what the callback left open, back to the state before the call, so callers can nest it in
	/// 	their own windows. Returns false if it crashed.
	///----------------------------------------------------------------------------------------------------
	bool GuardRender(const char* aName, GUI_RENDER aCallback, const char* aChannel);
}
