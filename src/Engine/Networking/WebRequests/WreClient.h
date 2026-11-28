///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WreClient.h
/// Description  :  Provides functions for web requests.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>

#pragma warning(push, 0)
#include "httplib/httplib.h"
#pragma warning(pop)

#include "Core/Logging/LogChannel.h"
#include "WreCache.h"
#include "WreResponse.h"

namespace Raidcore::Engine::Networking
{
	constexpr time_t HTTP_CONNECTION_TIMEOUT_SEC = 5;
	constexpr time_t HTTP_READ_TIMEOUT_SEC       = 10;
	constexpr time_t HTTP_WRITE_TIMEOUT_SEC      = 10;

	///----------------------------------------------------------------------------------------------------
	/// CHttpClient Class
	///----------------------------------------------------------------------------------------------------
	class CHttpClient : public Core::ILogChannel
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	- aBaseURL: URL base for the client.
		/// 	- aCacheDirectory: Directory which will contain the cached requests.
		/// 	- aCacheLifetime: Lifetime of a cache entry in seconds.
		///----------------------------------------------------------------------------------------------------
		CHttpClient(
			std::string           aBaseURL,
			std::filesystem::path aCacheDirectory = {},
			uint32_t              aCacheLifetime  = 0
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CHttpClient();

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Sends a http request and fetches the response.
		/// 	- aOverrideCacheLifetime(seconds) changes the cache lifetime to the given one. -1 means, don't change it.
		///----------------------------------------------------------------------------------------------------
		HttpResponse_t Get(std::string aEndpoint, std::string aParameters = "", int32_t aOverrideCacheLifetime = -1);

		///----------------------------------------------------------------------------------------------------
		/// Download:
		/// 	Downloads a remote resource to disk.
		///----------------------------------------------------------------------------------------------------
		HttpResponse_t Download(std::filesystem::path aOutPath, std::string aEndpoint, std::string aParameters = "");

		///----------------------------------------------------------------------------------------------------
		/// Stop:
		/// 	Aborts the request in flight and fails every later request. Safe to call from another thread.
		///----------------------------------------------------------------------------------------------------
		void Stop();

		///----------------------------------------------------------------------------------------------------
		/// SetBearerToken:
		/// 	Sends the token as "Authorization: Bearer" with every request.
		/// 	The token is dropped for the rest of the session if the server rejects it with HTTP 401.
		///----------------------------------------------------------------------------------------------------
		void SetBearerToken(const std::string& aToken);

		private:
		std::string      BaseURL;
		std::mutex       Mutex;
		httplib::Client* Client = nullptr;
		std::atomic_bool IsStopped = false;
		bool             HasBearerToken = false;

		CHttpCache*      Cache  = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// DownloadCleanup:
		/// 	Cleans up a file after a failed download.
		///----------------------------------------------------------------------------------------------------
		void DownloadCleanup(const std::filesystem::path& aOutPath, const std::string& aQuery);
	};
}
