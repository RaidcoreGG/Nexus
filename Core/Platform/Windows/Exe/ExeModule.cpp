///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExeModule.cpp
/// Description  :  Loaded module helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ExeModule.h"

namespace Raidcore::Core::Windows
{
	HMODULE GetCurrentModule()
	{
		HMODULE module = nullptr;
		GetModuleHandleExA(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
			reinterpret_cast<LPCSTR>(&GetCurrentModule),
			&module
		);
		return module;
	}

	std::filesystem::path GetModulePath(HMODULE aModule)
	{
		wchar_t path[MAX_PATH]{};
		GetModuleFileNameW(aModule, path, MAX_PATH);
		return path;
	}

	bool FindFunction(HMODULE aModule, LPVOID aFunction, LPCSTR aName)
	{
		FARPROC* fp = static_cast<FARPROC*>(aFunction);
		*fp = aModule ? GetProcAddress(aModule, aName) : nullptr;
		return *fp != nullptr;
	}
}
