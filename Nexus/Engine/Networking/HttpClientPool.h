///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HttpClientPool.h
/// Description  :  Contains the shared HTTP clients, one per host.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "Services/Networking/HttpClient.h"

namespace Raidcore::Engine
{
	///----------------------------------------------------------------------------------------------------
	/// CHttpClientPool Class
	/// 	Creates one client per host on first use and owns it.
	///----------------------------------------------------------------------------------------------------
	class CHttpClientPool
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	- aCacheRoot: Root of the per-host response caches.
		/// 	- aUserAgent: Sent with every request.
		///----------------------------------------------------------------------------------------------------
		CHttpClientPool(std::filesystem::path aCacheRoot, std::string aUserAgent);

		CHttpClientPool(CHttpClientPool const&) = delete;
		void operator=(CHttpClientPool const&) = delete;

		~CHttpClientPool() = default;

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the client for the URL's host, created on first use.
		///----------------------------------------------------------------------------------------------------
		Services::CHttpClient* Get(const std::string& aURL, bool aDisableCache = false);

		///----------------------------------------------------------------------------------------------------
		/// Stop:
		/// 	Stops every client, including ones created afterwards, so no request blocks shutdown.
		///----------------------------------------------------------------------------------------------------
		void Stop();

		private:
		std::filesystem::path                                         CacheRoot;
		std::string                                                   UserAgent;

		std::mutex                                                    Mutex;
		std::map<std::string, std::unique_ptr<Services::CHttpClient>> Clients;
		bool                                                          IsStopped = false;
	};
}
