///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExeGuard.h
/// Description  :  Calls foreign code and catches what it raises, so it cannot take the calling thread down.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <memory>
#include <string>
#include <type_traits>

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::Windows Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::Windows
{
	///----------------------------------------------------------------------------------------------------
	/// Fault_t Struct
	/// 	An exception caught by a guarded call.
	///----------------------------------------------------------------------------------------------------
	struct Fault_t
	{
		DWORD Code    = 0;
		void* Address = nullptr;
	};

	///----------------------------------------------------------------------------------------------------
	/// ToString:
	/// 	Returns "Exception 0x<code> at <module file name>+0x<offset>". Only the file name, never the path.
	///----------------------------------------------------------------------------------------------------
	std::string ToString(const Fault_t& aFault);

	///----------------------------------------------------------------------------------------------------
	/// InvokeGuarded:
	/// 	Calls aThunk(aContext) and catches any SEH exception it raises, access violations and C++
	/// 	exceptions included. Returns false and fills aFault if it caught one. Prefer Guard.
	///----------------------------------------------------------------------------------------------------
	bool InvokeGuarded(void (*aThunk)(void*), void* aContext, Fault_t* aFault);

	///----------------------------------------------------------------------------------------------------
	/// Guard:
	/// 	Calls aFunc() through InvokeGuarded, e.g. Guard([&] { result = aCallback(aArg); }, &fault).
	/// 	Returns false if it raised an exception; aFault is optional. Objects aFunc owns are not destroyed
	/// 	when an access violation unwinds it, so capture by reference.
	///----------------------------------------------------------------------------------------------------
	template<typename F>
	bool Guard(F&& aFunc, Fault_t* aFault = nullptr)
	{
		using Func = std::remove_reference_t<F>;

		Fault_t fault{};

		return InvokeGuarded(
			[](void* aContext) { (*static_cast<Func*>(aContext))(); },
			const_cast<void*>(static_cast<const void*>(std::addressof(aFunc))),
			aFault ? aFault : &fault
		);
	}
}
