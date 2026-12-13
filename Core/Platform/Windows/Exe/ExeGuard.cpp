///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExeGuard.cpp
/// Description  :  Calls foreign code and catches what it raises, so it cannot take the calling thread down.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ExeGuard.h"

#include <cstring>
#include <format>
#include <malloc.h>

namespace Raidcore::Core::Windows
{
	static int CaptureFault(EXCEPTION_POINTERS* aExcPointers, Fault_t* aFault)
	{
		aFault->Code    = aExcPointers->ExceptionRecord->ExceptionCode;
		aFault->Address = aExcPointers->ExceptionRecord->ExceptionAddress;
		return EXCEPTION_EXECUTE_HANDLER;
	}

	std::string ToString(const Fault_t& aFault)
	{
		HMODULE module = nullptr;
		GetModuleHandleExA(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			static_cast<LPCSTR>(aFault.Address),
			&module
		);

		char path[MAX_PATH]{};

		if (module) { GetModuleFileNameA(module, path, MAX_PATH); }

		const char* name = strrchr(path, '\\');
		name = name ? name + 1 : path;

		return std::format(
			"Exception 0x{:08X} at {}+0x{:X}",
			aFault.Code,
			*name ? name : "Unknown",
			reinterpret_cast<uintptr_t>(aFault.Address) - reinterpret_cast<uintptr_t>(module)
		);
	}

	/* __try forbids objects with destructors in its frame, hence the type-erased thunk. */
	bool InvokeGuarded(void (*aThunk)(void*), void* aContext, Fault_t* aFault)
	{
		__try
		{
			aThunk(aContext);
			return true;
		}
		__except (CaptureFault(GetExceptionInformation(), aFault))
		{
			/* The guard page is gone after an overflow, the next one would end the process. */
			if (aFault->Code == EXCEPTION_STACK_OVERFLOW) { _resetstkoflw(); }
			return false;
		}
	}
}
