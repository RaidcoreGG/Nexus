///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrWindow.h
/// Description  :  Definition for the renderer window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <cstdint>

namespace Raidcore::Engine::Graphics
{
	///----------------------------------------------------------------------------------------------------
	/// RenderWindow_t Struct
	///----------------------------------------------------------------------------------------------------
	struct RenderWindow_t
	{
		HWND     Handle = nullptr;
		uint32_t Width  = 0;
		uint32_t Height = 0;
	};
}
