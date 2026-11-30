///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptStyleSession.h
/// Description  :  State shared by the style pages of the options and their save/revert bar.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <functional>

#include "ExportStyleModal.h"
#include "ImportStyleModal.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// StyleSession_t Struct
	/// 	The edits of the shared ImGui style that are not saved yet, and the preset modals.
	///----------------------------------------------------------------------------------------------------
	struct StyleSession_t
	{
		bool              HasUnsaved  = false;
		CExportStyleModal ExportModal = {};
		CImportStyleModal ImportModal = {};
	};

	///----------------------------------------------------------------------------------------------------
	/// RenderStylePage:
	/// 	Renders aContent scrollable above the save/revert/preset bar of the session.
	///----------------------------------------------------------------------------------------------------
	void RenderStylePage(StyleSession_t& aSession, const std::function<void()>& aContent);
}
