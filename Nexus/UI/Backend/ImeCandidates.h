///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ImeCandidates.h
/// Description  :  Reads the IME candidate list and draws it with ImGui.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <vector>
#include <windows.h>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// ImeCandidates_t Struct
	/// 	The candidates of the current page, UTF-8 encoded.
	///----------------------------------------------------------------------------------------------------
	struct ImeCandidates_t
	{
		std::vector<std::string> Items;
		int                      Selected = -1;
	};

	///----------------------------------------------------------------------------------------------------
	/// QueryImeCandidates:
	/// 	Reads the active candidate list from TSF, falling back to IMM for legacy IMEs.
	/// 	Must be called on the window thread.
	///----------------------------------------------------------------------------------------------------
	ImeCandidates_t QueryImeCandidates(HWND aWindow);

	///----------------------------------------------------------------------------------------------------
	/// RenderImeCandidates:
	/// 	Draws the candidates below the text line starting at aLineTop.
	///----------------------------------------------------------------------------------------------------
	void RenderImeCandidates(const ImeCandidates_t& aCandidates, const ImVec2& aLineTop);
}
