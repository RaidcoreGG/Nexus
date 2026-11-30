///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPagedView.h
/// Description  :  Side navigation with the active page shown beside it.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CPagedView Class
	/// 	A navigation list on the left and the active page on the right, in place of a tab bar.
	///----------------------------------------------------------------------------------------------------
	class CPagedView
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// AddHeader:
		/// 	Adds a heading to the navigation. A string label is shown as it is (names, not translations).
		///----------------------------------------------------------------------------------------------------
		void AddHeader(CText aLabel);
		void AddHeader(std::string aLabel);

		///----------------------------------------------------------------------------------------------------
		/// AddPage:
		/// 	Adds a page. The first page added is active, unless it replaces the active page of Clear.
		///----------------------------------------------------------------------------------------------------
		void AddPage(const char* aGlyph, CText aLabel, std::function<void()> aRender);
		void AddPage(const char* aGlyph, std::string aLabel, std::function<void()> aRender);

		///----------------------------------------------------------------------------------------------------
		/// Clear:
		/// 	Removes all entries to add them again. A page added with the label of the active one stays active.
		///----------------------------------------------------------------------------------------------------
		void Clear();

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders the navigation and the active page into the available region.
		///----------------------------------------------------------------------------------------------------
		void Render();

		private:
		struct Entry_t
		{
			const char*           Glyph  = nullptr;
			CText                 Label  = {};
			std::string           Name   = {};
			std::function<void()> Render = nullptr;

			const char* GetLabel() const;
		};

		std::vector<Entry_t> Entries;
		size_t               Active      = SIZE_MAX;
		std::string          ActiveLabel = {};

		void Add(Entry_t aEntry);
	};
}
