///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddProvider.h
/// Description  :  Update provider helpers for addons.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "AddEnum.h"
#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// GetProviderFromUrl:
	/// 	Returns the update provider that serves the given URL.
	/// 	Returns None, if the URL has no http(s) host.
	///----------------------------------------------------------------------------------------------------
	inline EUpdateProvider GetProviderFromUrl(const std::string& aUrl)
	{
		std::string host = Core::Url::GetHost(aUrl);

		if (host.empty())
		{
			return EUpdateProvider::None;
		}

		if (host == "github.com" || host == "www.github.com")
		{
			return EUpdateProvider::GitHub;
		}

		if (host == "raidcore.gg")
		{
			return EUpdateProvider::Raidcore;
		}

		return EUpdateProvider::Direct;
	}

	///----------------------------------------------------------------------------------------------------
	/// ToString:
	/// 	Returns the name of the update provider.
	///----------------------------------------------------------------------------------------------------
	inline const char* ToString(EUpdateProvider aProvider)
	{
		switch (aProvider)
		{
			case EUpdateProvider::None:     { return "None";     }
			case EUpdateProvider::Raidcore: { return "Raidcore"; }
			case EUpdateProvider::GitHub:   { return "GitHub";   }
			case EUpdateProvider::Direct:   { return "Direct";   }
			case EUpdateProvider::Self:     { return "Self";     }
		}

		return "(unknown)";
	}
}
