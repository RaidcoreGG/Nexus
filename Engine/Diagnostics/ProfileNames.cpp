///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ProfileNames.cpp
/// Description  :  Contains optional helpers that resolve names to compose marker names from.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ProfileNames.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string_view>
#include <windows.h>

namespace Raidcore::Engine::Diagnostics
{
	static std::mutex                                   s_Mutex;
	static std::map<HMODULE, std::string>               s_ModuleNames;
	static std::map<const void*, std::string>           s_FunctionNames;
	static std::map<const std::type_info*, std::string> s_TypeNames;

	static HMODULE GetModule(const void* aAddress)
	{
		HMODULE module = nullptr;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCSTR>(aAddress), &module);
		return module;
	}

	///----------------------------------------------------------------------------------------------------
	/// FindExport:
	/// 	Returns the name aModule exports aRva under, or nullptr.
	///----------------------------------------------------------------------------------------------------
	static const char* FindExport(HMODULE aModule, DWORD aRva)
	{
		const BYTE*              base = reinterpret_cast<const BYTE*>(aModule);
		const IMAGE_DOS_HEADER*  dos  = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const IMAGE_NT_HEADERS*  nt   = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
		const IMAGE_DATA_DIRECTORY& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];

		if (directory.VirtualAddress == 0 || directory.Size == 0) { return nullptr; }

		const IMAGE_EXPORT_DIRECTORY* exports   = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + directory.VirtualAddress);
		const DWORD*                  functions = reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);
		const DWORD*                  names     = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
		const WORD*                   ordinals  = reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);

		for (DWORD i = 0; i < exports->NumberOfNames; i++)
		{
			if (functions[ordinals[i]] == aRva)
			{
				return reinterpret_cast<const char*>(base + names[i]);
			}
		}

		return nullptr;
	}

	std::string GetModuleName(const void* aAddress)
	{
		const HMODULE module = GetModule(aAddress);

		const std::lock_guard<std::mutex> lock(s_Mutex);

		auto it = s_ModuleNames.find(module);

		if (it == s_ModuleNames.end())
		{
			char path[MAX_PATH]{};

			if (module) { GetModuleFileNameA(module, path, MAX_PATH); }

			/* Only the file name: a full path would reveal the user's directories. */
			const char* name = strrchr(path, '\\');
			name = name ? name + 1 : path;

			it = s_ModuleNames.emplace(module, *name ? name : "Unknown").first;
		}

		return it->second;
	}

	std::string GetFunctionName(const void* aAddress)
	{
		const std::lock_guard<std::mutex> lock(s_Mutex);

		auto it = s_FunctionNames.find(aAddress);

		if (it == s_FunctionNames.end())
		{
			const HMODULE module = GetModule(aAddress);
			const DWORD   rva    = module ? static_cast<DWORD>(static_cast<const BYTE*>(aAddress) - reinterpret_cast<const BYTE*>(module)) : 0;
			const char*   name   = module ? FindExport(module, rva) : nullptr;

			char offset[32];
			snprintf(offset, sizeof(offset), "0x%lX", static_cast<unsigned long>(rva));

			it = s_FunctionNames.emplace(aAddress, name ? name : offset).first;
		}

		return it->second;
	}

	std::string GetTypeName(const std::type_info& aType)
	{
		const std::lock_guard<std::mutex> lock(s_Mutex);

		auto it = s_TypeNames.find(&aType);

		if (it == s_TypeNames.end())
		{
			/* MSVC names types "class Namespace::CName". */
			std::string_view name = aType.name();
			name = name.substr(0, name.find('<'));

			const size_t scope = name.rfind("::");
			const size_t space = name.rfind(' ');

			if (scope != std::string_view::npos)      { name.remove_prefix(scope + 2); }
			else if (space != std::string_view::npos) { name.remove_prefix(space + 1); }

			it = s_TypeNames.emplace(&aType, std::string(name)).first;
		}

		return it->second;
	}
}
