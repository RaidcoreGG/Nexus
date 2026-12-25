///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinHttpClient.cpp
/// Description  :  Windows implementation of Core/Networking/HttpClient.h using WinHTTP.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Services/Networking/HttpClient.h"

#include <windows.h>
#include <winhttp.h>

#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"
#include "Core/Platform/Common/File.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::Services
{
	constexpr int     HTTP_MAX_REDIRECTS  = 10;
	constexpr char    HTTP_STOPPED_ERROR[] = "Client stopped.";
	constexpr size_t  HTTP_ERROR_BODY_MAX  = 512;

	static std::string GetStatusError(uint32_t aStatusCode, const std::string& aBody)
	{
		std::string error = "HTTP " + std::to_string(aStatusCode) + " " + StatusCodeToMessage(aStatusCode);

		std::string excerpt;

		for (char c : aBody)
		{
			if (c == '\r' || c == '\n' || c == '\t') { c = ' '; }
			if (static_cast<unsigned char>(c) < 0x20) { continue; }
			if (c == ' ' && (excerpt.empty() || excerpt.back() == ' ')) { continue; }

			excerpt += c;
		}

		while (!excerpt.empty() && excerpt.back() == ' ')
		{
			excerpt.pop_back();
		}

		if (excerpt.length() > HTTP_ERROR_BODY_MAX)
		{
			excerpt.resize(HTTP_ERROR_BODY_MAX);

			/* Do not cut a UTF-8 sequence in half. */
			while (!excerpt.empty() && (static_cast<unsigned char>(excerpt.back()) & 0xC0) == 0x80) { excerpt.pop_back(); }
			if (!excerpt.empty() && (static_cast<unsigned char>(excerpt.back()) & 0x80)) { excerpt.pop_back(); }

			excerpt += "...";
		}

		return excerpt.empty() ? error : error + ". Response: " + excerpt;
	}

	static std::string GetWinHttpError(DWORD aError)
	{
		std::string message;
		wchar_t* buffer = nullptr;

		DWORD length = ::FormatMessageW(
			FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
			::GetModuleHandleW(L"winhttp.dll"),
			aError,
			0,
			reinterpret_cast<LPWSTR>(&buffer),
			0,
			nullptr
		);

		if (length > 0 && buffer)
		{
			message = Core::Str::ToString(std::wstring(buffer, length));
		}

		if (buffer)
		{
			::LocalFree(buffer);
		}

		while (!message.empty() && (message.back() == '\r' || message.back() == '\n' || message.back() == ' ' || message.back() == '.'))
		{
			message.pop_back();
		}

		return "WinHTTP Error " + std::to_string(aError) + (message.empty() ? "" : ": " + message);
	}

	static bool QueryHeader(HINTERNET aRequest, DWORD aInfoLevel, std::wstring& aOutValue)
	{
		DWORD size = 0;
		::WinHttpQueryHeaders(aRequest, aInfoLevel, WINHTTP_HEADER_NAME_BY_INDEX, WINHTTP_NO_OUTPUT_BUFFER, &size, WINHTTP_NO_HEADER_INDEX);

		if (::GetLastError() != ERROR_INSUFFICIENT_BUFFER || size == 0)
		{
			return false;
		}

		std::wstring value(size / sizeof(wchar_t), L'\0');

		if (!::WinHttpQueryHeaders(aRequest, aInfoLevel, WINHTTP_HEADER_NAME_BY_INDEX, value.data(), &size, WINHTTP_NO_HEADER_INDEX))
		{
			return false;
		}

		value.resize(size / sizeof(wchar_t));
		aOutValue = std::move(value);
		return true;
	}

	static bool IsRedirect(DWORD aStatusCode)
	{
		return aStatusCode == 301 || aStatusCode == 302 || aStatusCode == 303 || aStatusCode == 307 || aStatusCode == 308;
	}

	CHttpClient::CHttpClient(std::string aBaseURL, std::filesystem::path aCacheDirectory, uint32_t aCacheLifetime, std::string aUserAgent) : Core::ILogChannel("Networking")
	{
		this->BaseURL = Core::Url::GetBase(aBaseURL); /* Sanitize the URL. */

		/* WinHttpCrackUrl needs a scheme, a bare host defaults to http like before. */
		std::wstring url = Core::Str::ToWString(Core::Url::GetHostOffset(this->BaseURL) > 0 ? this->BaseURL : "http://" + this->BaseURL);

		URL_COMPONENTS components{};
		components.dwStructSize     = sizeof(components);
		components.dwHostNameLength = static_cast<DWORD>(-1);

		if (!::WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.length()), 0, &components))
		{
			this->InitError = GetWinHttpError(::GetLastError());
		}
		else
		{
			std::wstring host(components.lpszHostName, components.dwHostNameLength);
			this->IsSecure = components.nScheme == INTERNET_SCHEME_HTTPS;
			this->Host     = host;
			this->Port     = components.nPort;

			std::wstring userAgent = Core::Str::ToWString(aUserAgent);

			this->Session = ::WinHttpOpen(userAgent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

			/* Automatic proxy needs Windows 8.1, older systems and some Wine versions reject it. */
			if (!this->Session)
			{
				this->Session = ::WinHttpOpen(userAgent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
			}

			if (this->Session)
			{
				const int connectMs = static_cast<int>(HTTP_CONNECTION_TIMEOUT_SEC * 1000);
				const int readMs    = static_cast<int>(HTTP_READ_TIMEOUT_SEC * 1000);
				const int writeMs   = static_cast<int>(HTTP_WRITE_TIMEOUT_SEC * 1000);

				::WinHttpSetTimeouts(this->Session, connectMs, connectMs, writeMs, readMs);

				this->Connection = ::WinHttpConnect(this->Session, host.c_str(), components.nPort, 0);
			}

			if (!this->Connection)
			{
				this->InitError = GetWinHttpError(::GetLastError());
			}
		}

		if (!this->InitError.empty())
		{
			this->LogWarning("[%s] Could not create client: %s", this->BaseURL.c_str(), this->InitError.c_str());
		}

		this->LogDebug(
			"CHttpClient(BaseURL: %s, CacheDirectory: %s, CacheLifetime: %d, UserAgent: %s)",
			this->BaseURL.c_str(),
			aCacheDirectory.string().c_str(),
			aCacheLifetime,
			aUserAgent.c_str()
		);

		/* If caching is enabled. */
		if (!aCacheDirectory.empty() && aCacheLifetime > 0)
		{
			this->Cache = new CHttpCache(aCacheDirectory, aCacheLifetime);
		}
	}

	CHttpClient::~CHttpClient()
	{
		/* If caching was enabled. */
		if (this->Cache)
		{
			delete this->Cache;
			this->Cache = nullptr;
		}

		{
			const std::lock_guard<std::mutex> lock(this->RequestMutex);

			if (this->Request)
			{
				::WinHttpCloseHandle(this->Request);
				this->Request = nullptr;
			}
		}

		if (this->Connection)
		{
			::WinHttpCloseHandle(this->Connection);
			this->Connection = nullptr;
		}

		if (this->Session)
		{
			::WinHttpCloseHandle(this->Session);
			this->Session = nullptr;
		}

		::SecureZeroMemory(this->BearerToken.data(), this->BearerToken.size());

		this->LogDebug("~CHttpClient(%s)", this->BaseURL.c_str());
	}

	void CHttpClient::Stop()
	{
		this->IsStopped = true;

		/* Closing the request handle makes the blocking WinHTTP call in flight return. */
		const std::lock_guard<std::mutex> lock(this->RequestMutex);

		if (this->Request)
		{
			::WinHttpCloseHandle(this->Request);
			this->Request = nullptr;
		}
	}

	void CHttpClient::SetBearerToken(const std::string& aToken)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		::SecureZeroMemory(this->BearerToken.data(), this->BearerToken.size());
		this->BearerToken = aToken;
	}

	HttpResponse_t CHttpClient::Get(std::string aEndpoint, std::string aParameters, int32_t aOverrideCacheLifetime)
	{
		std::string query = Core::Url::GetQuery(aEndpoint, aParameters);

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->IsStopped)
		{
			HttpResponse_t stopped{};
			stopped.Error = HTTP_STOPPED_ERROR;
			return stopped;
		}

		if (this->Cache)
		{
			if (HttpResponse_t* cachedResult = this->Cache->Retrieve(query, aOverrideCacheLifetime))
			{
				this->LogDebug(
					"Returning cached result for \"%s\".",
					query.c_str()
				);
				return *cachedResult;
			}
		}

		HttpResponse_t result{};
		int64_t contentLength = -1;

		/* Copied, since storing the response may replace the cache entry. */
		HttpResponse_t stale{};
		bool hasStale = false;

		if (this->Cache)
		{
			if (HttpResponse_t* staleResult = this->Cache->RetrieveStale(query))
			{
				stale = *staleResult;
				hasStale = true;
			}
		}

		auto append = [&result](const char* aData, size_t aLength)
		{
			result.Content.append(aData, aLength);
			return true;
		};

		result.Time = Core::Time::GetTimestamp();
		bool success = this->Perform(query, append, result, contentLength, hasStale ? stale.ETag : "");

		if (success && !this->BearerToken.empty() && result.StatusCode == 401)
		{
			this->LogWarning("[%s] Bearer token was rejected. Continuing without it.", this->BaseURL.c_str());
			::SecureZeroMemory(this->BearerToken.data(), this->BearerToken.size());
			this->BearerToken.clear();

			result = HttpResponse_t{};
			result.Time = Core::Time::GetTimestamp();
			success = this->Perform(query, append, result, contentLength, hasStale ? stale.ETag : "");
		}

		if (success && hasStale && result.StatusCode == 304)
		{
			this->LogDebug("Revalidated cached result for \"%s\".", query.c_str());

			stale.Time = result.Time;
			result = std::move(stale);
		}
		else if (!success)
		{
			result.Content.clear();
			this->LogWarning(
				"[%s] Request \"%s\" failed: %s",
				this->BaseURL.c_str(),
				query.c_str(),
				result.Error.c_str()
			);
		}
		else if (result.StatusCode >= 400 || result.StatusCode == 304)
		{
			result.Error = GetStatusError(result.StatusCode, result.Content);
		}

		if (this->Cache)
		{
			this->Cache->Store(query, result);
		}

		return result;
	}

	HttpResponse_t CHttpClient::GetHeaders(std::string aEndpoint, std::string aParameters)
	{
		std::string query = Core::Url::GetQuery(aEndpoint, aParameters);

		const std::lock_guard<std::mutex> lock(this->Mutex);

		HttpResponse_t result{};

		if (this->IsStopped)
		{
			result.Error = HTTP_STOPPED_ERROR;
			return result;
		}

		int64_t contentLength = -1;

		result.Time = Core::Time::GetTimestamp();
		bool success = this->Perform(query, nullptr, result, contentLength, "", L"HEAD");

		/* Some hosts refuse HEAD, e.g. links that are signed for GET only. */
		if (success && result.StatusCode >= 400 && result.StatusCode != 404)
		{
			result = HttpResponse_t{};
			result.Time = Core::Time::GetTimestamp();
			success = this->Perform(query, nullptr, result, contentLength);
		}

		if (success && result.StatusCode >= 400)
		{
			result.Error = GetStatusError(result.StatusCode, "");
		}

		return result;
	}

	HttpResponse_t CHttpClient::Download(std::filesystem::path aOutPath, std::string aEndpoint, std::string aParameters)
	{
		std::string query = Core::Url::GetQuery(aEndpoint, aParameters);

		const std::lock_guard<std::mutex> lock(this->Mutex);

		HttpResponse_t result{};
		result.Time = Core::Time::GetTimestamp();

		if (this->IsStopped)
		{
			result.Error = HTTP_STOPPED_ERROR;
			return result;
		}

		size_t bytesWritten = 0;
		Core::CAtomicFile file(aOutPath);

		if (!file.IsOpen())
		{
			this->LogWarning(
				"[%s] Error downloading from \"%s\" to \"%s\". Could not open file.",
				this->BaseURL.c_str(),
				query.c_str(),
				aOutPath.string().c_str()
			);

			result.Error = "IO Error: Could not open file.";

			return result;
		}

		int64_t contentLength = -1;
		std::string errorBody;

		auto write = [&](const char* aData, size_t aLength)
		{
			/* An error body is kept for the log instead of ending up in the file. */
			if (result.StatusCode != 200)
			{
				if (errorBody.size() <= HTTP_ERROR_BODY_MAX)
				{
					errorBody.append(aData, (std::min)(aLength, HTTP_ERROR_BODY_MAX + 1 - errorBody.size()));
				}
				return !this->IsStopped;
			}

			if (!file.Write(aData, aLength)) { return false; }
			bytesWritten += aLength;
			return !this->IsStopped;
		};

		if (!this->Perform(query, write, result, contentLength))
		{
			this->DownloadCleanup(aOutPath, query, result.Error);
			return result;
		}

		if (result.StatusCode != 200)
		{
			result.Error = GetStatusError(result.StatusCode, errorBody);
		}
		else if (bytesWritten == 0)
		{
			result.Error = "No bytes were written.";
		}
		else if (contentLength >= 0 && bytesWritten != static_cast<uint64_t>(contentLength))
		{
			result.Error = "Content-Length mismatch. Expected " + std::to_string(contentLength) + " bytes, received " + std::to_string(bytesWritten) + ".";
		}
		else if (!file.Commit())
		{
			result.Error = "IO Error: Could not replace file.";
		}

		if (!result.Error.empty())
		{
			this->DownloadCleanup(aOutPath, query, result.Error);
		}

		return result;
	}

	bool CHttpClient::Perform(
		const std::string&                               aQuery,
		const std::function<bool(const char*, size_t)>& aOnData,
		HttpResponse_t&                                  aResponse,
		int64_t&                                         aContentLength,
		const std::string&                               aIfNoneMatch,
		const wchar_t*                                   aMethod
	)
	{
		aContentLength = -1;

		if (!this->InitError.empty())
		{
			aResponse.Error = this->InitError;
			return false;
		}

		std::string path     = aQuery;
		bool        isSecure = this->IsSecure;

		struct RedirectConnection_t
		{
			HINTERNET     Handle = nullptr;
			std::wstring  Host;
			INTERNET_PORT Port   = 0;

			void Reset()
			{
				if (this->Handle)
				{
					::WinHttpCloseHandle(this->Handle);
					this->Handle = nullptr;
				}
			}

			~RedirectConnection_t() { this->Reset(); }
		} redirectConnection;

		for (int redirects = 0;; redirects++)
		{
			HINTERNET request = ::WinHttpOpenRequest(
				redirectConnection.Handle ? redirectConnection.Handle : this->Connection,
				aMethod,
				Core::Str::ToWString(path).c_str(),
				nullptr,
				WINHTTP_NO_REFERER,
				WINHTTP_DEFAULT_ACCEPT_TYPES,
				isSecure ? WINHTTP_FLAG_SECURE : 0
			);

			if (!request)
			{
				aResponse.Error = GetWinHttpError(::GetLastError());
				return false;
			}

			{
				const std::lock_guard<std::mutex> lock(this->RequestMutex);
				this->Request = request;
			}

			auto release = [&]()
			{
				const std::lock_guard<std::mutex> lock(this->RequestMutex);

				if (this->Request == request)
				{
					::WinHttpCloseHandle(request);
					this->Request = nullptr;
				}
			};

			auto fail = [&](const std::string& aError)
			{
				release();
				aResponse.Error = this->IsStopped ? HTTP_STOPPED_ERROR : aError;
				return false;
			};

			/* Stop may have run after the handle was created but before it was published. */
			if (this->IsStopped)
			{
				return fail(HTTP_STOPPED_ERROR);
			}

			/* Followed manually: keeps the token on this host, and Wine's WinHTTP loses the query of cross-host redirects. */
			DWORD feature = WINHTTP_DISABLE_REDIRECTS;

			if (!::WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &feature, sizeof(feature)))
			{
				return fail(GetWinHttpError(::GetLastError()));
			}

			if (!redirectConnection.Handle && !this->BearerToken.empty())
			{
				std::wstring header = L"Authorization: Bearer " + Core::Str::ToWString(this->BearerToken);
				BOOL added = ::WinHttpAddRequestHeaders(request, header.c_str(), static_cast<DWORD>(-1), WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
				DWORD error = ::GetLastError();
				::SecureZeroMemory(header.data(), header.size() * sizeof(wchar_t));

				if (!added)
				{
					return fail(GetWinHttpError(error));
				}
			}

			if (!aIfNoneMatch.empty())
			{
				std::wstring header = L"If-None-Match: " + Core::Str::ToWString(aIfNoneMatch);

				if (!::WinHttpAddRequestHeaders(request, header.c_str(), static_cast<DWORD>(-1), WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE))
				{
					return fail(GetWinHttpError(::GetLastError()));
				}
			}

			if (!::WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
				|| !::WinHttpReceiveResponse(request, nullptr))
			{
				return fail(GetWinHttpError(::GetLastError()));
			}

			DWORD status = 0;
			DWORD statusSize = sizeof(status);

			if (!::WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
			{
				return fail(GetWinHttpError(::GetLastError()));
			}

			aResponse.StatusCode = status;

			if (IsRedirect(status))
			{
				std::wstring location;
				bool hasLocation = QueryHeader(request, WINHTTP_QUERY_LOCATION, location) && !location.empty();

				release();

				if (redirects >= HTTP_MAX_REDIRECTS)
				{
					aResponse.Error = "Too many redirects.";
					return false;
				}

				if (!hasLocation)
				{
					aResponse.Error = "Redirect without a Location header.";
					return false;
				}

				if (location.starts_with(L"//"))
				{
					location = (isSecure ? L"https:" : L"http:") + location;
				}
				else if (location.starts_with(L'/'))
				{
					path = Core::Str::ToString(location);
					continue;
				}

				URL_COMPONENTS components{};
				components.dwStructSize      = sizeof(components);
				components.dwHostNameLength  = static_cast<DWORD>(-1);
				components.dwUrlPathLength   = static_cast<DWORD>(-1);
				components.dwExtraInfoLength = static_cast<DWORD>(-1);

				/* The location is not logged, it may carry signed access parameters. */
				if (!::WinHttpCrackUrl(location.c_str(), static_cast<DWORD>(location.length()), 0, &components) || components.dwHostNameLength == 0)
				{
					aResponse.Error = "Redirect to an invalid location.";
					return false;
				}

				const bool toSecure = components.nScheme == INTERNET_SCHEME_HTTPS;

				if (isSecure && !toSecure)
				{
					aResponse.Error = "Redirect from HTTPS to HTTP refused.";
					return false;
				}

				std::wstring toHost(components.lpszHostName, components.dwHostNameLength);
				std::wstring toPath(components.lpszUrlPath, components.dwUrlPathLength);
				toPath.append(components.lpszExtraInfo, components.dwExtraInfoLength);

				path     = toPath.empty() ? "/" : Core::Str::ToString(toPath);
				isSecure = toSecure;

				auto isTarget = [&](const std::wstring& aHost, INTERNET_PORT aPort)
				{
					return aPort == components.nPort && ::_wcsicmp(aHost.c_str(), toHost.c_str()) == 0;
				};

				if (isTarget(this->Host, this->Port) && toSecure == this->IsSecure)
				{
					redirectConnection.Reset();
					continue;
				}

				if (redirectConnection.Handle && isTarget(redirectConnection.Host, redirectConnection.Port))
				{
					continue;
				}

				redirectConnection.Reset();
				redirectConnection.Handle = ::WinHttpConnect(this->Session, toHost.c_str(), components.nPort, 0);

				if (!redirectConnection.Handle)
				{
					aResponse.Error = GetWinHttpError(::GetLastError());
					return false;
				}

				redirectConnection.Host = toHost;
				redirectConnection.Port = components.nPort;
				continue;
			}

			std::wstring contentLength;
			if (QueryHeader(request, WINHTTP_QUERY_CONTENT_LENGTH, contentLength))
			{
				aContentLength = _wcstoi64(contentLength.c_str(), nullptr, 10);
			}

			std::wstring etag;
			if (QueryHeader(request, WINHTTP_QUERY_ETAG, etag))
			{
				aResponse.ETag = Core::Str::ToString(etag);
			}

			std::wstring lastModified;
			if (QueryHeader(request, WINHTTP_QUERY_LAST_MODIFIED, lastModified))
			{
				aResponse.LastModified = (std::max)(Core::Time::LastModifiedToTimestamp(Core::Str::ToString(lastModified)), 0LL);
			}

			if (!aOnData)
			{
				release();
				return true;
			}

			char buffer[16384];

			for (;;)
			{
				DWORD bytesRead = 0;

				if (!::WinHttpReadData(request, buffer, sizeof(buffer), &bytesRead))
				{
					return fail(GetWinHttpError(::GetLastError()));
				}

				if (bytesRead == 0)
				{
					break;
				}

				if (!aOnData(buffer, bytesRead))
				{
					return fail("Request aborted.");
				}
			}

			release();
			return true;
		}
	}

	void CHttpClient::DownloadCleanup(const std::filesystem::path& aOutPath, const std::string& aQuery, const std::string& aError)
	{
		this->LogWarning(
			"[%s] Download \"%s\" to \"%s\" failed: %s",
			this->BaseURL.c_str(),
			aQuery.c_str(),
			aOutPath.filename().string().c_str(),
			aError.c_str()
		);

		try
		{
			if (std::filesystem::exists(aOutPath))
			{
				std::filesystem::remove(aOutPath);
			}
		}
		catch (...)
		{
			this->LogWarning(
				"[%s] Subsequently failed deleting \"%s.\" for failed download \"%s\".",
				this->BaseURL.c_str(),
				aOutPath.string().c_str(),
				aQuery.c_str()
			);
		}
	}
}
