///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HttpClientPool.cpp
/// Description  :  Contains the shared HTTP clients, one per host.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "HttpClientPool.h"

#include <windows.h>
#include <cstdint>

#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Core/Networking/Url.h"

namespace Raidcore::Engine
{
	CHttpClientPool::CHttpClientPool(std::filesystem::path aCacheRoot, std::string aUserAgent)
		: CacheRoot(std::move(aCacheRoot))
		, UserAgent(std::move(aUserAgent))
	{
	}

	Services::CHttpClient* CHttpClientPool::Get(const std::string& aURL, bool aDisableCache)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		std::string baseurl = Core::Url::GetBase(aURL);

		std::string baseurl_noprotocol = baseurl;
		baseurl_noprotocol = Core::Str::Replace(baseurl_noprotocol, "http://", "");
		baseurl_noprotocol = Core::Str::Replace(baseurl_noprotocol, "https://", "");

		auto it = this->Clients.find(baseurl_noprotocol);

		if (it != this->Clients.end())
		{
			return it->second.get();
		}

		std::filesystem::path cachedir = this->CacheRoot / baseurl_noprotocol;
		uint32_t cacheLifetime = 30 * 60; // 30 minutes

		if (baseurl == "https://api.raidcore.gg")
		{
			cacheLifetime = 5 * 60; // 5 minutes
		}
		else if (baseurl == "https://api.github.com")
		{
			cacheLifetime = 60 * 60; // 60 minutes
		}

		std::unique_ptr<Services::CHttpClient> client = aDisableCache
			? std::make_unique<Services::CHttpClient>(baseurl, std::filesystem::path{}, 0, this->UserAgent)
			: std::make_unique<Services::CHttpClient>(baseurl, cachedir, cacheLifetime, this->UserAgent);

		if (this->IsStopped)
		{
			client->Stop();
		}

		if (baseurl == "https://api.github.com")
		{
			DWORD length = ::GetEnvironmentVariableA("GH_TOKEN", nullptr, 0);

			if (length > 1)
			{
				std::string token(length, '\0');
				token.resize(::GetEnvironmentVariableA("GH_TOKEN", token.data(), length));
				client->SetBearerToken(token);
				::SecureZeroMemory(token.data(), token.size());
				Core::LogInfo("Networking", "Using GitHub token from GH_TOKEN for api.github.com.");
			}
		}

		Services::CHttpClient* result = client.get();
		this->Clients.emplace(baseurl_noprotocol, std::move(client));

		return result;
	}

	void CHttpClientPool::Stop()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->IsStopped = true;

		for (auto& [url, client] : this->Clients)
		{
			client->Stop();
		}
	}
}
