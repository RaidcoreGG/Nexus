///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ProfileNames.h
/// Description  :  Contains optional helpers that resolve names to compose marker names from.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <typeinfo>

namespace Raidcore::Engine::Diagnostics
{
	///----------------------------------------------------------------------------------------------------
	/// GetModuleName:
	/// 	Returns the file name of the module that contains aAddress, e.g. "module.dll", or "Unknown".
	///----------------------------------------------------------------------------------------------------
	std::string GetModuleName(const void* aAddress);

	template<typename T>
	std::string GetModuleName(T* aFunction)
	{
		return GetModuleName(reinterpret_cast<const void*>(aFunction));
	}

	///----------------------------------------------------------------------------------------------------
	/// GetFunctionName:
	/// 	Returns the exported name of the function at aAddress, otherwise its offset in its module, e.g.
	/// 	"0x1A2B0".
	///----------------------------------------------------------------------------------------------------
	std::string GetFunctionName(const void* aAddress);

	template<typename T>
	std::string GetFunctionName(T* aFunction)
	{
		return GetFunctionName(reinterpret_cast<const void*>(aFunction));
	}

	///----------------------------------------------------------------------------------------------------
	/// GetTypeName:
	/// 	Returns the name of aType without namespaces, e.g. "CComponent".
	///----------------------------------------------------------------------------------------------------
	std::string GetTypeName(const std::type_info& aType);

	///----------------------------------------------------------------------------------------------------
	/// GetTypeName:
	/// 	Returns the name of the type aObject is, without namespaces.
	///----------------------------------------------------------------------------------------------------
	template<typename T>
	std::string GetTypeName(const T& aObject)
	{
		return GetTypeName(typeid(aObject));
	}
}
