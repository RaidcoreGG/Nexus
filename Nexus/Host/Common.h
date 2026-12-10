///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Common.h
/// Description  :  Contains the version and build of Nexus.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Core/Versioning/Version.h"

namespace Raidcore::Host
{
	///----------------------------------------------------------------------------------------------------
	/// GetVersion:
	/// 	Returns the version of Nexus.
	///----------------------------------------------------------------------------------------------------
	const Core::Version_t& GetVersion();

	///----------------------------------------------------------------------------------------------------
	/// GetBuild:
	/// 	Returns the configuration and branch Nexus was built from, e.g. "release/main".
	///----------------------------------------------------------------------------------------------------
	const char* GetBuild();
}
