///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExeCrashHandler.h
/// Description  :  Unhandled exception crash logger.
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
	typedef LPTOP_LEVEL_EXCEPTION_FILTER(WINAPI* SETUNHANDLEDEXCEPTIONFILTER)(LPTOP_LEVEL_EXCEPTION_FILTER aFilter);

	///----------------------------------------------------------------------------------------------------
	/// StackEntry_t Struct
	///----------------------------------------------------------------------------------------------------
	struct StackEntry_t
	{
		char     FileName[MAX_PATH];
		char     FunctionName[MAX_PATH];
		uint32_t LineNumber;
		char     ModuleName[MAX_PATH];
		uint64_t ModuleOffset;
		uint64_t Address;
		uint64_t Frame;
	};

	///----------------------------------------------------------------------------------------------------
	/// CCrashHandler Class
	///----------------------------------------------------------------------------------------------------
	class CCrashHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CCrashHandler(std::filesystem::path aCrashLogPath, std::filesystem::path aCrashStackPath);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CCrashHandler();

		///----------------------------------------------------------------------------------------------------
		/// OnFilterReplaced:
		/// 	For a host that detours SetUnhandledExceptionFilter to keep this filter installed.
		/// 	Stores aFilter to run after ours and returns what the detour should return.
		///----------------------------------------------------------------------------------------------------
		LPTOP_LEVEL_EXCEPTION_FILTER OnFilterReplaced(LPTOP_LEVEL_EXCEPTION_FILTER aFilter);

		///----------------------------------------------------------------------------------------------------
		/// SetOriginalSetFilter:
		/// 	Passes the original SetUnhandledExceptionFilter of such a detour, used to restore the previous filter.
		///----------------------------------------------------------------------------------------------------
		void SetOriginalSetFilter(SETUNHANDLEDEXCEPTIONFILTER aOriginal);

		private:
		char                         LogPath[MAX_PATH];
		char                         StackPath[MAX_PATH];
		LPTOP_LEVEL_EXCEPTION_FILTER PrevFilter;        /* Runs after ours: set before us, or the latest set after us. */
		SETUNHANDLEDEXCEPTIONFILTER  SetFilter;
		SYSTEM_INFO                  SystemInfo;
		DWORD                        MachineType;
		StackEntry_t                 Callstack[64];
		size_t                       CallstackSize;

		///----------------------------------------------------------------------------------------------------
		/// OnUnhandledException:
		/// 	Logs the unhandled exception, then passes it to the previous filter.
		///----------------------------------------------------------------------------------------------------
		static LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* aExcPointers);
	};
}
