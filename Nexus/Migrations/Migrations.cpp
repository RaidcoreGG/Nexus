///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Migrations.cpp
/// Description  :  Upgrades files left by older versions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Migrations.h"

#include <filesystem>
#include <string>

#include "Build/Version.h"

/* The version is the build date, so a migration stops compiling from its removal month on. */
#define MIGRATION(aFunction, aRemoveYear, aRemoveMonth)                                              \
	static_assert(V_MAJOR * 12 + V_MINOR < (aRemoveYear) * 12 + (aRemoveMonth),                      \
		"Migration " #aFunction " is due for removal (" #aRemoveYear "-" #aRemoveMonth ").");        \
	aFunction

namespace Raidcore::Migrations
{
	static void RemoveUnpackedLocales(const Engine::CPaths* aPaths)
	{
		for (const char* lang : { "en", "de", "fr", "es", "cn", "kr", "br", "cz", "it", "pl", "ru" })
		{
			std::error_code ec;
			std::filesystem::remove(aPaths->GetDataDirectory() / "Locales" / (std::string(lang) + "_Main.json"), ec);
		}
	}

	static void RemoveArcdpsIntegration(const Engine::CPaths* aPaths)
	{
		std::error_code ec;
		std::filesystem::remove(aPaths->GetDataDirectory() / "arcdps_integration64.dll", ec);
	}

	void Run(const Engine::CPaths* aPaths)
	{
		/*        Function                 Remove in */
		MIGRATION(RemoveUnpackedLocales(aPaths),   2027, 3);
		MIGRATION(RemoveArcdpsIntegration(aPaths), 2027, 3);
	}
}
