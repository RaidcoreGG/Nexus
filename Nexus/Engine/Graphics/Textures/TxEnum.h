///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  TxEnum.h
/// Description  :  Enumerations for textures.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Raidcore::Engine::Graphics
{
	///----------------------------------------------------------------------------------------------------
	/// ETextureStage Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class ETextureStage : uint32_t
	{
		None        = 0,
		Prepare     = 1,
		Ready       = 2,
		Done        = 3,
		Creating    = 4,
		INVALID     = UINT32_MAX
	};
}
