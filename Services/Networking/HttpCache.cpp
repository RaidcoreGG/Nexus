///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HttpCache.cpp
/// Description  :  Cache implementation for web requests.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "HttpCache.h"

#include <fstream>

#include "Core/Platform/Common/File.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::Services
{
	CHttpCache::CHttpCache(std::filesystem::path aDirectory, uint32_t aLifetime)
	{
		this->Directory = aDirectory;
		std::filesystem::create_directories(aDirectory);
		this->Lifetime = aLifetime;
	}

	void CHttpCache::Store(std::string aQuery, const HttpResponse_t& aResponse)
	{
		if (!aResponse.Success()) { return; }

		auto it = this->Entries.find(aQuery);

		if (it != this->Entries.end())
		{
			it->second = aResponse;
		}
		else
		{
			this->Entries.emplace(aQuery, aResponse);
		}

		std::filesystem::path cachepath = this->GetCachePath(aQuery);
		std::filesystem::create_directories(cachepath.parent_path());
		json cacheJSON =
		{
			{ "Time",       aResponse.Time       },
			{ "StatusCode", aResponse.StatusCode },
			{ "Error",      aResponse.Error      },
			{ "Content",    aResponse.Content    },
			{ "ETag",       aResponse.ETag       }
		};

		Core::WriteFileAtomic(cachepath, cacheJSON.dump(1, '\t') + "\n");
	}

	HttpResponse_t* CHttpCache::Retrieve(std::string aQuery, int32_t aLifetimeOverride)
	{
		HttpResponse_t* entry = this->Load(aQuery);

		if (!entry) { return nullptr; }

		long long now = Core::Time::GetTimestamp();
		uint32_t maxAge = aLifetimeOverride > -1 ? aLifetimeOverride : this->Lifetime;

		if (now - entry->Time < maxAge)
		{
			return entry;
		}

		/* Expired entries with an ETag are kept, so the next request can revalidate them. */
		if (entry->ETag.empty())
		{
			this->Remove(aQuery);
		}

		return nullptr;
	}

	HttpResponse_t* CHttpCache::RetrieveStale(std::string aQuery)
	{
		HttpResponse_t* entry = this->Load(aQuery);

		if (!entry || entry->ETag.empty()) { return nullptr; }

		return entry;
	}

	HttpResponse_t* CHttpCache::Load(const std::string& aQuery)
	{
		auto it = this->Entries.find(aQuery);

		if (it != this->Entries.end())
		{
			return &it->second;
		}

		std::filesystem::path cachepath = this->GetCachePath(aQuery);

		if (!std::filesystem::exists(cachepath))
		{
			return nullptr;
		}

		HttpResponse_t cachedResponse{};

		try
		{
			std::ifstream file(cachepath);
			json cacheJSON = json::parse(file);
			file.close();

			if (!(cacheJSON.is_object()
				&& cacheJSON.contains("Time")
				&& cacheJSON.contains("StatusCode")
				&& cacheJSON.contains("Error")
				&& cacheJSON.contains("Content")))
			{
				throw "Json is invalid format.";
			}

			cacheJSON["Time"].get_to(cachedResponse.Time);
			cacheJSON["StatusCode"].get_to(cachedResponse.StatusCode);
			cacheJSON["Error"].get_to(cachedResponse.Error);
			cacheJSON["Content"].get_to(cachedResponse.Content);
			cachedResponse.ETag = cacheJSON.value("ETag", "");
		}
		catch (...)
		{
			/* Entry must be invalid, attempt deleting it. */
			try
			{
				std::filesystem::remove(cachepath);
			}
			catch (...) {}

			return nullptr;
		}

		return &this->Entries.emplace(aQuery, std::move(cachedResponse)).first->second;
	}

	void CHttpCache::Remove(const std::string& aQuery)
	{
		this->Entries.erase(aQuery);

		try
		{
			std::filesystem::remove(this->GetCachePath(aQuery));
		}
		catch (...) {}
	}

	void CHttpCache::Flush(bool aCleanupOnDisk)
	{
		this->Entries.clear();

		if (aCleanupOnDisk)
		{
			/* Remove entire directory tree. */
			std::filesystem::remove_all(this->Directory);

			/* Recreate root directory. */
			std::filesystem::create_directories(this->Directory);
		}
	}

	std::filesystem::path CHttpCache::GetCachePath(const std::string& aQuery)
	{
		return this->Directory / (NormalizeQuery(aQuery) + ".json");
	}
}
