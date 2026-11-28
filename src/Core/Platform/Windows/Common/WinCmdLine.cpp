///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinCmdLine.cpp
/// Description  :  Windows implementation of Core/Platform/Common/CmdLine.h.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Core/Platform/Common/CmdLine.h"

#include <vector>
#include <windows.h>
#include <shellapi.h>

#include "Core/Basics/Str.h"

namespace Raidcore::Core::CmdLine
{
	static const std::vector<std::string>& GetArguments()
	{
		static const std::vector<std::string> s_Arguments = []()
		{
			std::vector<std::string> args;

			int argc = 0;
			LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
			if (!argv)
			{
				return args;
			}

			for (int i = 0; i < argc; i++)
			{
				args.push_back(Str::ToString(argv[i]));
			}

			LocalFree(argv);

			return args;
		}();

		return s_Arguments;
	}

	bool HasArgument(const std::string& aArgument)
	{
		const std::vector<std::string>& args = GetArguments();

		std::string arg = Str::ToLower(aArgument);

		for (const std::string& str : args)
		{
			if (arg == Str::ToLower(str)) { return true; }
		}

		return false;
	}

	std::string GetArgumentValue(const std::string& aArgument)
	{
		const std::vector<std::string>& args = GetArguments();

		std::string arg = Str::ToLower(aArgument);

		for (size_t i = 0; i < args.size(); i++)
		{
			if (arg == Str::ToLower(args[i]))
			{
				if (i < args.size() - 1)
				{
					return args[i + 1];
				}

				break;
			}
		}

		return "";
	}
}
