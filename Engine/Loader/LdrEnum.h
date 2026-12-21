///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LdrEnum.h
/// Description  :  Enumerations for the loader.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Raidcore::Engine
{
	///----------------------------------------------------------------------------------------------------
	/// EAddonState Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddonState : uint32_t
	{
		None,
		NotLoaded,
		LoadError, /* Not loaded, the load failed for a reason that a retry does not fix. */
		Loaded
	};
}
