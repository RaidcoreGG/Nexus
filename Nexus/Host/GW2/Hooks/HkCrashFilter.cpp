///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HkCrashFilter.cpp
/// Description  :  Keeps the crash handler's exception filter installed.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "HkCrashFilter.h"

#include <windows.h>

#include "Services/Hooking/minhook/mh_hook.h"

namespace Raidcore::GW2::Hooks
{
	static Core::Windows::CCrashHandler* s_CrashHandler = nullptr;
	static LPVOID                        s_Target       = nullptr;

	static LPTOP_LEVEL_EXCEPTION_FILTER WINAPI OnSetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER aFilter)
	{
		return s_CrashHandler->OnFilterReplaced(aFilter);
	}

	void HookCrashFilter(Core::Windows::CCrashHandler* aCrashHandler)
	{
		if (!aCrashHandler || s_Target) { return; }

		HMODULE kernelBase = ::GetModuleHandleW(L"kernelbase.dll");
		LPVOID  target     = kernelBase ? ::GetProcAddress(kernelBase, "SetUnhandledExceptionFilter") : nullptr;
		LPVOID  original   = nullptr;

		if (!target || MH_CreateHook(target, (LPVOID)&OnSetUnhandledExceptionFilter, &original) != EMHStatus::MH_OK)
		{
			return;
		}

		/* Published before enabling, the detour may run on another thread right away. */
		s_CrashHandler = aCrashHandler;
		aCrashHandler->SetOriginalSetFilter((Core::Windows::SETUNHANDLEDEXCEPTIONFILTER)original);

		if (MH_EnableHook(target) != EMHStatus::MH_OK)
		{
			aCrashHandler->SetOriginalSetFilter(::SetUnhandledExceptionFilter);
			MH_RemoveHook(target);
			return;
		}

		s_Target = target;
	}

	void ReattachCrashFilter()
	{
		if (s_Target)
		{
			MH_EnableHook(s_Target);
		}
	}
}
