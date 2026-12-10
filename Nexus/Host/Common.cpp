///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Common.cpp
/// Description  :  Contains the version and build of Nexus.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Common.h"

#include "Build/Branch.h"
#include "Build/Version.h"

namespace Raidcore::Host
{
	const Core::Version_t& GetVersion()
	{
		static const Core::Version_t s_Version =
		{
			V_MAJOR,
			V_MINOR,
			V_BUILD,
			V_REVISION
		};
		return s_Version;
	}

	const char* GetBuild()
	{
#ifdef _DEBUG
		return "debug/" BRANCH_NAME;
#else
		return "release/" BRANCH_NAME;
#endif
	}
}
