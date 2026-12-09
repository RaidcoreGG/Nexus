///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  FontSet.h
/// Description  :  Fonts a composer adds on top of the default fonts.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IFontSet Interface
	/// 	Fonts of a game, loaded after the default fonts and again whenever the fonts are reloaded.
	///----------------------------------------------------------------------------------------------------
	class IFontSet
	{
		public:
		virtual ~IFontSet() = default;

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Registers the fonts with the font manager. aUserFont is the user's font file, empty if none,
		/// 	to merge into the fonts of the set.
		///----------------------------------------------------------------------------------------------------
		virtual void Load(const std::filesystem::path& aUserFont) = 0;
	};
}
