///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Paths.cpp
/// Description  :  Contains the game-agnostic paths.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Paths.h"

#include "Core/Platform/Windows/Exe/ExeModule.h"

namespace Raidcore::Engine
{
	CPaths::CPaths()
	{
		/* The executable, not the working directory: a launcher may start the game elsewhere. */
		this->Root   = Core::Windows::GetModulePath(nullptr).parent_path();
		this->Addons = this->Root / "addons";
		this->Common = this->Addons / "common";
		this->Data   = this->Addons / "Nexus";
		this->Temp   = this->Data / "Temp";

		for (const std::filesystem::path* dir : { &this->Addons, &this->Common, &this->Data, &this->Temp })
		{
			std::filesystem::create_directories(*dir);
		}
	}

	const std::filesystem::path& CPaths::GetRootDirectory() const
	{
		return this->Root;
	}

	const std::filesystem::path& CPaths::GetAddonsDirectory() const
	{
		return this->Addons;
	}

	const std::filesystem::path& CPaths::GetCommonDirectory() const
	{
		return this->Common;
	}

	const std::filesystem::path& CPaths::GetDataDirectory() const
	{
		return this->Data;
	}

	const std::filesystem::path& CPaths::GetTempDirectory() const
	{
		return this->Temp;
	}
}
