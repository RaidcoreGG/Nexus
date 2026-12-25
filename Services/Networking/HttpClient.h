///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HttpClient.h
/// Description  :  Provides functions for web requests.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>

#include "Core/Logging/LogChannel.h"
#include "HttpCache.h"
#include "HttpResponse.h"

namespace Raidcore::Services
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
		/// 	- aUserAgent: Value of the "User-Agent" header sent with every request.
		///----------------------------------------------------------------------------------------------------
		CHttpClient(
			std::string           aBaseURL,
			std::filesystem::path aCacheDirectory = {},
			uint32_t              aCacheLifetime  = 0,
			std::string           aUserAgent      = "Raidcore"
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
		/// GetHeaders:
		/// 	Fetches the status, ETag and Last-Modified of a remote resource without its content. Never cached.
		///----------------------------------------------------------------------------------------------------
		HttpResponse_t GetHeaders(std::string aEndpoint, std::string aParameters = "");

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
		/// 	The token is only sent to this client's host, redirects to another host follow without it.
		///----------------------------------------------------------------------------------------------------
		void SetBearerToken(const std::string& aToken);

		private:
		std::string      BaseURL;
		std::mutex       Mutex;
		std::atomic_bool IsStopped = false;
		std::string      BearerToken;
		std::string      InitError;

		/* WinHTTP handles, kept opaque so this header needs no Windows headers. */
		void*            Session    = nullptr;
		void*            Connection = nullptr;
		bool             IsSecure   = false;
		std::wstring     Host;
		uint16_t         Port       = 0;

		std::mutex       RequestMutex;
		void*            Request    = nullptr;

		CHttpCache*      Cache      = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// Perform:
		/// 	Sends a request and streams the body to aOnData, which returns false to abort.
		/// 	Without aOnData the body is not read.
		/// 	Follows redirects, also to other hosts. HTTPS to HTTP redirects are refused.
		/// 	Sets StatusCode and, on a transport error, Error of aResponse. Returns false on a transport error.
		/// 	aContentLength is -1 if the response has no Content-Length header.
		/// 	aIfNoneMatch is sent as "If-None-Match" if not empty. The response ETag is stored in aResponse.
		///----------------------------------------------------------------------------------------------------
		bool Perform(
			const std::string&                               aQuery,
			const std::function<bool(const char*, size_t)>& aOnData,
			HttpResponse_t&                                  aResponse,
			int64_t&                                         aContentLength,
			const std::string&                               aIfNoneMatch = "",
			const wchar_t*                                   aMethod      = L"GET"
		);

		///----------------------------------------------------------------------------------------------------
		/// DownloadCleanup:
		/// 	Logs aError and cleans up a file after a failed download.
		///----------------------------------------------------------------------------------------------------
		void DownloadCleanup(const std::filesystem::path& aOutPath, const std::string& aQuery, const std::string& aError);
	};
}
