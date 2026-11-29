///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Path.cpp
/// Description  :  Path helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Path.h"

namespace Raidcore::Core
{
	std::filesystem::path GetUnusedPath(const std::filesystem::path& aPath)
	{
		std::filesystem::path probe = aPath;

		std::filesystem::path dir      = aPath.parent_path();
		std::string           filename = aPath.stem().string();
		std::string           ext      = aPath.extension().string();

		int i = 0;
		while (std::filesystem::exists(probe))
		{
			i++;
			probe = dir / (filename + std::to_string(i) + ext);
		}

		return probe;
	}
}
