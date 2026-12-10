///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExeModule.h
/// Description  :  Loaded module helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <filesystem>

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::Windows Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::Windows
{
	///----------------------------------------------------------------------------------------------------
	/// GetCurrentModule:
	/// 	Returns the handle of the module this code is linked into.
	///----------------------------------------------------------------------------------------------------
	HMODULE GetCurrentModule();

	///----------------------------------------------------------------------------------------------------
	/// GetModulePath:
	/// 	Returns the file of a loaded module; nullptr is the executable.
	///----------------------------------------------------------------------------------------------------
	std::filesystem::path GetModulePath(HMODULE aModule);

	///----------------------------------------------------------------------------------------------------
	/// FindFunction:
	/// 	Writes the address of the export aName to aFunction. Returns true if it was found.
	///----------------------------------------------------------------------------------------------------
	bool FindFunction(HMODULE aModule, LPVOID aFunction, LPCSTR aName);
}
