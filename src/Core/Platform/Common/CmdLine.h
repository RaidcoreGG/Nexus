///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CmdLine.h
/// Description  :  Command line argument lookup.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::CmdLine Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::CmdLine
{
	///----------------------------------------------------------------------------------------------------
	/// HasArgument:
	/// 	Returns true if the command line contains the given argument, ignoring case.
	///----------------------------------------------------------------------------------------------------
	bool HasArgument(const std::string& aArgument);

	///----------------------------------------------------------------------------------------------------
	/// GetArgumentValue:
	/// 	Returns the value following the given argument, or an empty string.
	///----------------------------------------------------------------------------------------------------
	std::string GetArgumentValue(const std::string& aArgument);
}
