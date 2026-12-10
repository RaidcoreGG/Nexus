///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Main.cpp
/// Description  :  Primary Nexus entry point, selects the game runtime.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include <windows.h>
#include <memory>

#include "Engine/Runtime/Runtime.h"
#include "Host/GW2/GW2Runtime.h"

namespace Raidcore
{
	static std::unique_ptr<Engine::CRuntime> CreateRuntime()
	{
		/* Fixed until game detection exists. */
		return std::make_unique<GW2::CRuntime>();
	}
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
		case DLL_PROCESS_ATTACH:
		{
			DisableThreadLibraryCalls(hModule);
			Raidcore::Engine::CRuntime::Select(Raidcore::CreateRuntime());
			break;
		}
		case DLL_PROCESS_DETACH:
		{
			Raidcore::Engine::CRuntime::Get()->Shutdown(1);
			break;
		}
	}
	return true;
}
