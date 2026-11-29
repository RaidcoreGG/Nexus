///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HkCrashFilter.h
/// Description  :  Keeps the crash handler's exception filter installed.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Core/Platform/Windows/Exe/ExeCrashHandler.h"

namespace Raidcore::GW2::Hooks
{
	///----------------------------------------------------------------------------------------------------
	/// HookCrashFilter:
	/// 	Detours SetUnhandledExceptionFilter, so filters set later, e.g. by ArcDPS, run after the crash
	/// 	handler instead of replacing it. Requires MinHook to be initialized.
	///----------------------------------------------------------------------------------------------------
	void HookCrashFilter(Core::Windows::CCrashHandler* aCrashHandler);

	///----------------------------------------------------------------------------------------------------
	/// ReattachCrashFilter:
	/// 	Re-enables the SetUnhandledExceptionFilter hook after all hooks were disabled.
	///----------------------------------------------------------------------------------------------------
	void ReattachCrashFilter();
}
