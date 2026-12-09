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
	static std::unique_ptr<Engine::CRuntime> CreateRuntime(HMODULE aModule)
	{
		/* Fixed until game detection exists. */
		return std::make_unique<GW2::CRuntime>(aModule);
	}
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
		case DLL_PROCESS_ATTACH:
		{
			DisableThreadLibraryCalls(hModule);
			Raidcore::Engine::CRuntime::Select(Raidcore::CreateRuntime(hModule));
			break;
		}
		case DLL_PROCESS_DETACH:
		{
			Raidcore::Engine::CRuntime* runtime = Raidcore::Engine::CRuntime::Get();
			runtime->Shutdown(1);
			runtime->OnProcessDetach();
			break;
		}
	}
	return true;
}
