///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Paths.h
/// Description  :  Contains the game-agnostic paths.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>

namespace Raidcore::Engine
{
	///----------------------------------------------------------------------------------------------------
	/// CPaths Class
	/// 	The directories every game shares. A file or directory only one component uses is built by that
	/// 	component from these.
	///----------------------------------------------------------------------------------------------------
	class CPaths
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Builds the directories and creates them.
		///----------------------------------------------------------------------------------------------------
		CPaths();

		///----------------------------------------------------------------------------------------------------
		/// GetRootDirectory:
		/// 	Returns the directory of the game executable, the root of every other directory.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetRootDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// GetAddonsDirectory:
		/// 	Returns <ROOT>/addons.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetAddonsDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// GetCommonDirectory:
		/// 	Returns <ROOT>/addons/common, shared by the addons.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetCommonDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// GetDataDirectory:
		/// 	Returns the host's own directory, <ROOT>/addons/Nexus.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetDataDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// GetTempDirectory:
		/// 	Returns <DATA>/Temp.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetTempDirectory() const;

		private:
		std::filesystem::path Root;
		std::filesystem::path Addons;
		std::filesystem::path Common;
		std::filesystem::path Data;
		std::filesystem::path Temp;
	};
}
