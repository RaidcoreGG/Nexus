///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPagedSection.h
/// Description  :  A set of pages another component adds to a paged view.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "UI/Controls/CtlPagedView.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IPagedSection Interface
	/// 	Pages a composer adds to a page that hosts a paged view, e.g. the game specific binds.
	///----------------------------------------------------------------------------------------------------
	class IPagedSection
	{
		public:
		virtual ~IPagedSection() = default;

		///----------------------------------------------------------------------------------------------------
		/// Refresh:
		/// 	Rebuilds the cached data, before the host adds the pages again.
		///----------------------------------------------------------------------------------------------------
		virtual void Refresh() {}

		///----------------------------------------------------------------------------------------------------
		/// AddPages:
		/// 	Adds the headers and pages of the section to the view.
		///----------------------------------------------------------------------------------------------------
		virtual void AddPages(CPagedView& aPages) = 0;
	};
}
