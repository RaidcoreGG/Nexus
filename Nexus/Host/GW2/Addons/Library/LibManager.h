///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibManager.h
/// Description  :  Manager for available addon libraries.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/Loader/Loader.h"
#include "Engine/Networking/HttpClientPool.h"
#include "Engine/Runtime/Paths.h"
#include "Core/Logging/LogChannel.h"
#include "Services/Networking/HttpClient.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "LibAddon.h"
#include "LibNotify.h"

namespace Raidcore::GW2
{
	constexpr std::chrono::minutes LIBRARY_REFRESH_INTERVAL{ 30 };

	///----------------------------------------------------------------------------------------------------
	/// CLibraryMgr Class
	///----------------------------------------------------------------------------------------------------
	class CLibraryMgr
		: public Core::ILogChannel
		, public ILibraryUpdateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CLibraryMgr(Engine::CLoader* aLoader, CConfigMgr* aConfigMgr, const Engine::CPaths* aPaths, Engine::CHttpClientPool* aHttpClients);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CLibraryMgr();

		///----------------------------------------------------------------------------------------------------
		/// Update:
		/// 	Updates the library addon definitions and categories from the available sources.
		///----------------------------------------------------------------------------------------------------
		void Update();

		///----------------------------------------------------------------------------------------------------
		/// AddSource:
		/// 	Adds a source for library addons definitions. Entries listed by several sources are merged.
		///----------------------------------------------------------------------------------------------------
		void AddSource(std::string aURL);

		///----------------------------------------------------------------------------------------------------
		/// SetCategorySource:
		/// 	Sets the source for the addon categories.
		///----------------------------------------------------------------------------------------------------
		void SetCategorySource(std::string aURL);

		///----------------------------------------------------------------------------------------------------
		/// Install:
		/// 	Installs the addons on a worker task, in the given order. Dependencies are not added.
		///----------------------------------------------------------------------------------------------------
		void Install(const std::vector<uint32_t>& aSignatures);

		///----------------------------------------------------------------------------------------------------
		/// IsInstalling:
		/// 	Returns true if the addon is currently being installed.
		///----------------------------------------------------------------------------------------------------
		bool IsInstalling(uint32_t aSignature) const;

		///----------------------------------------------------------------------------------------------------
		/// GetLibrary:
		/// 	Returns a copy of the addons Nexus loads, everything except ArcDPS extensions.
		///----------------------------------------------------------------------------------------------------
		std::vector<LibraryAddon_t> GetLibrary() const;

		///----------------------------------------------------------------------------------------------------
		/// GetExtensions:
		/// 	Returns a copy of the addons that extend the given parent addon.
		///----------------------------------------------------------------------------------------------------
		std::vector<LibraryAddon_t> GetExtensions(uint32_t aParentSignature) const;

		///----------------------------------------------------------------------------------------------------
		/// GetCategories:
		/// 	Returns a copy of the addon categories.
		///----------------------------------------------------------------------------------------------------
		std::vector<LibraryCategory_t> GetCategories() const;

		private:
		Engine::CLoader*                                        Loader      = nullptr;
		CConfigMgr*                                             ConfigMgr   = nullptr;
		const Engine::CPaths*                                   Paths       = nullptr;
		Engine::CHttpClientPool*                                HttpClients = nullptr;

		mutable std::mutex                                      Mutex;
		std::unordered_map<std::string, Services::CHttpClient*> Sources;
		std::string                                      CategorySource;
		std::vector<LibraryAddon_t>                      Addons;
		std::vector<LibraryCategory_t>                   Categories;
		std::unordered_set<uint32_t>                     Installing;

		///----------------------------------------------------------------------------------------------------
		/// InstallInternal:
		/// 	Downloads and installs the library entry. Blocking.
		///----------------------------------------------------------------------------------------------------
		bool InstallInternal(const LibraryAddon_t& aAddon);

		///----------------------------------------------------------------------------------------------------
		/// ResolveGitHubRelease:
		/// 	Fallback for entries without a listed release, resolves the latest .dll asset via the GitHub API.
		///----------------------------------------------------------------------------------------------------
		bool ResolveGitHubRelease(const LibraryAddon_t& aAddon, LibraryRelease_t& aOutRelease);
	};
}
