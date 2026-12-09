///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptStyleSession.h
/// Description  :  State shared by the style pages of the options and their save/revert bar.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <functional>


namespace Raidcore::UI
{
	class CExportStyleModal;
	class CImportStyleModal;
	class CStyleMgr;

	///----------------------------------------------------------------------------------------------------
	/// StyleSession_t Struct
	/// 	The edits of the shared ImGui style that are not saved yet.
	///----------------------------------------------------------------------------------------------------
	struct StyleSession_t
	{
		bool           HasUnsaved = false;
		UI::CStyleMgr*  Style      = nullptr;
		UI::CExportStyleModal* ExportStyle = nullptr;
		UI::CImportStyleModal* ImportStyle = nullptr;
	};

	///----------------------------------------------------------------------------------------------------
	/// RenderStylePage:
	/// 	Renders aContent scrollable above the save/revert/preset bar of the session.
	///----------------------------------------------------------------------------------------------------
	void RenderStylePage(StyleSession_t& aSession, const std::function<void()>& aContent);
}
