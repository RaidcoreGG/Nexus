///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WreClient.cpp
/// Description  :  Provides functions for web requests.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "WreClient.h"

#include "Core/Platform/Common/File.h"
#include "Core/Logging/LogApi.h"
#include "Core/Networking/Url.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::Engine::Networking
{
	CHttpClient::CHttpClient(std::string aBaseURL, std::filesystem::path aCacheDirectory, uint32_t aCacheLifetime) : Core::ILogChannel("Networking")
	{
		this->BaseURL = Core::Url::GetBase(aBaseURL); /* Sanitize the URL. */
		this->Client = new httplib::Client(this->BaseURL);
		this->Client->enable_server_certificate_verification(Core::Url::UsingHTTPS(this->BaseURL));
		this->Client->set_follow_location(true);
		this->Client->set_connection_timeout(HTTP_CONNECTION_TIMEOUT_SEC);
		this->Client->set_read_timeout(HTTP_READ_TIMEOUT_SEC);
		this->Client->set_write_timeout(HTTP_WRITE_TIMEOUT_SEC);

		this->LogDebug(
			"CHttpClient(BaseURL: %s, CacheDirectory: %s, CacheLifetime: %d)",
			this->BaseURL.c_str(),
			aCacheDirectory.string().c_str(),
			aCacheLifetime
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

		delete this->Client;
		this->Client = nullptr;

		this->LogDebug("~CHttpClient(%s)", this->BaseURL.c_str());
	}

	void CHttpClient::Stop()
	{
		this->IsStopped = true;
		this->Client->stop();
	}

	void CHttpClient::SetBearerToken(const std::string& aToken)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->Client->set_bearer_token_auth(aToken);
		this->HasBearerToken = !aToken.empty();
	}

	HttpResponse_t CHttpClient::Get(std::string aEndpoint, std::string aParameters, int32_t aOverrideCacheLifetime)
	{
		std::string query = Core::Url::GetQuery(aEndpoint, aParameters);

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->IsStopped)
		{
			HttpResponse_t stopped{};
			stopped.Error = "Client stopped.";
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
		result.Time = Core::Time::GetTimestamp();

		httplib::Result getResult = this->Client->Get(query);

		if (this->HasBearerToken && getResult && getResult->status == 401)
		{
			this->LogWarning("[%s] Bearer token was rejected. Continuing without it.", this->BaseURL.c_str());
			this->Client->set_bearer_token_auth("");
			this->HasBearerToken = false;
			getResult = this->Client->Get(query);
		}

		if (getResult.error() != httplib::Error::Success)
		{
			result.Error = "Lib Error: " + httplib::to_string(getResult.error());
		}

		if (getResult)
		{
			result.StatusCode = getResult->status;
			result.Content = getResult->body;

			if (getResult->status >= 400)
			{
				result.Error = StatusCodeToMessage(getResult->status);
			}
		}
		else
		{
			result.Error = "Lib Result was nullptr.";
			this->LogCritical(
				"Lib Result was nullptr for \"%s\". Lib Error: %s",
				query.c_str(),
				httplib::to_string(getResult.error()).c_str()
			);
		}

		if (this->Cache)
		{
			this->Cache->Store(query, result);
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
			result.Error = "Client stopped.";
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

		httplib::Result downloadResult = this->Client->Get(query, [&](const char* data, size_t data_length) {
			if (!file.Write(data, data_length)) { return false; }
			bytesWritten += data_length;
			return !this->IsStopped;
		});

		if (!downloadResult)
		{
			result.Error = "Lib Error: " + httplib::to_string(downloadResult.error());
			this->DownloadCleanup(aOutPath, query);
			return result;
		}

		bool success = true;

		result.StatusCode = downloadResult->status;

		if (downloadResult.error() != httplib::Error::Success)
		{
			result.Error = "Lib Error: " + httplib::to_string(downloadResult.error());
			success = false;
		}

		if (bytesWritten == 0)
		{
			result.Error = "No bytes were written.";
			success = false;
		}

		size_t contentLength = 0;
		if (downloadResult.value().has_header("Content-Length"))
		{
			contentLength = downloadResult.value().get_header_value_u64("Content-Length");

			if (bytesWritten > 0 && bytesWritten != contentLength)
			{
				result.Error = "Content-Length / Bytes Written mismatch.";
				success = false;
			}
		}

		if (downloadResult->status != 200)
		{
			result.Error = "Non HTTP 200 response.";
			success = false;
		}

		if (success && !file.Commit())
		{
			result.Error = "IO Error: Could not replace file.";
			success = false;
		}

		if (!success)
		{
			this->DownloadCleanup(aOutPath, query);
		}

		return result;
	}

	void CHttpClient::DownloadCleanup(const std::filesystem::path& aOutPath, const std::string& aQuery)
	{
		this->LogWarning(
			"[%s] Error downloading from \"%s\" to \"%s\".",
			this->BaseURL.c_str(),
			aQuery.c_str(),
			aOutPath.string().c_str()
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
