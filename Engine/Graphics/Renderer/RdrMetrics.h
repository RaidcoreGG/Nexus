///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrMetrics.h
/// Description  :  Definition for the renderer metrics.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Raidcore::Engine::Graphics
{
	///----------------------------------------------------------------------------------------------------
	/// RenderMetrics_t Struct
	///----------------------------------------------------------------------------------------------------
	struct RenderMetrics_t
	{
		uint64_t FrameCount = 0;
	};
}
