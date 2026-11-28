///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibManager.cpp
/// Description  :  Manager for available addon libraries.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "LibManager.h"

#include "Core/Platform/Common/Path.h"
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "Host/GW2/Addons/AddEnum.h"
#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"

namespace Raidcore::GW2
{
	CLibraryMgr::CLibraryMgr(Engine::CLoader* aLoader) : Core::ILogChannel("Library")
	{
		this->Loader = aLoader;
	}

	CLibraryMgr::~CLibraryMgr()
	{
		this->Loader = nullptr;
	}

	void CLibraryMgr::Update()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->Addons.clear();

		for (auto& [url, client] : this->Sources)
		{
			std::string endpoint = Core::Url::GetEndpoint(url);

			Engine::Networking::HttpResponse_t result = client->Get(endpoint);

			if (!result.Success())
			{
				this->LogWarning(
					"Failed to fetch addon library from \"%s\".\n\tStatus: %s\n\tError: %s",
					url.c_str(),
					result.Status().c_str(),
					result.Error.c_str()
				);
				continue;
			}

			try
			{
				json libJSON = result.ContentJSON();

				if (libJSON.is_null())
				{
					this->LogWarning("\"%s\" had an empty response.", url.c_str());
					continue;
				}

				if (!libJSON.is_array())
				{
					this->LogWarning("\"%s\" does not conform to library specification.", url.c_str());
					continue;
				}

				for (json& addonJSON : libJSON)
				{
					this->Addons.push_back(addonJSON);
				}
			}
			catch (...)
			{
				this->LogWarning("Unknown error processing \"%s\".", url.c_str());
			}
		}
	}

	void CLibraryMgr::AddSource(std::string aURL)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->Sources.find(aURL);

		if (it != this->Sources.end())
		{
			this->LogInfo("Source already exists: %s", aURL.c_str());
			return;
		}

		this->Sources.emplace(aURL, GW2::CContext::GetContext()->GetHttpClient(aURL));
	}

	void CLibraryMgr::Install(uint32_t aSignature)
	{
		/* Already installed. */
		if (this->Loader->IsTrackedSafe(aSignature)) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = std::find_if(this->Addons.begin(), this->Addons.end(), [aSignature](const LibraryAddon_t& aAddon) {
			return aAddon.Signature == aSignature;
		});

		/* Does not exist in library. */
		if (it == this->Addons.end()) { return; }

		LibraryAddon_t& addon = *it;

		std::string filename;

		if (!addon.FriendlyFilename.empty())
		{
			filename = addon.FriendlyFilename;
		}

		std::filesystem::path tmpPath    = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_TEMP) / filename);
		std::filesystem::path targetPath = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_ADDONS) / filename);

		/* If Github repository, resolve direct download url. */
		std::string downloadUrl = addon.DownloadURL;

		if (Core::Str::Contains(downloadUrl, "https://github.com"))
		{
			Engine::Networking::CHttpClient* ghapiclient = GW2::CContext::GetContext()->GetHttpClient("https://api.github.com");

			Engine::Networking::HttpResponse_t result = ghapiclient->Get("/repos" + Core::Url::GetEndpoint(downloadUrl) + "/releases/latest");

			if (!result.Success())
			{
				this->LogWarning(
					"Failed to resolve addon download URL for \"%s\".\n\tStatus: %s\n\tError: %s",
					downloadUrl.c_str(),
					result.Status().c_str(),
					result.Error.c_str()
				);
				return;
			}

			try
			{
				json releaseJSON = result.ContentJSON();

				if (releaseJSON.is_null())
				{
					this->LogWarning("\"%s\" had an empty response when resolving.", downloadUrl.c_str());
					return;
				}

				if (releaseJSON["assets"].is_null())
				{
					this->LogWarning("\"%s\" had no assets when resolving.", downloadUrl.c_str());
					return;
				}

				if (!releaseJSON["assets"].is_array())
				{
					this->LogWarning("\"%s\" had assets was not an array when resolving.", downloadUrl.c_str());
					return;
				}

				bool found = false;

				for (json& asset : releaseJSON["assets"])
				{
					if (asset.is_null()) { continue; }
					if (asset.is_array()) { continue; } // sanity

					if (asset["name"].is_null()) { continue; }
					if (asset["browser_download_url"].is_null()) { continue; }

					if (!Core::HasExtension(asset["name"].get<std::string>(), ".dll")) { continue; }

					if (filename.empty())
					{
						filename = asset["name"];
					}

					downloadUrl = asset["browser_download_url"];
					found = true;
					break; /* Download the first result. */
				}

				if (!found)
				{
					this->LogWarning("No asset found for \"%s\".", downloadUrl.c_str());
					return;
				}
			}
			catch (...)
			{
				this->LogWarning("Unknown error processing resolution of \"%s\".", downloadUrl.c_str());
			}
		}

		/* Neither friendly filename nor resolved via github. Use normalized addon name. */
		if (filename.empty())
		{
			filename = Core::Str::Normalize(addon.Name) + ".dll";
		}

		Engine::Networking::CHttpClient* client = GW2::CContext::GetContext()->GetHttpClient(downloadUrl, /*disablecache=*/ true);

		std::string endpoint = Core::Url::GetEndpoint(downloadUrl);

		Engine::Networking::HttpResponse_t result = client->Download(tmpPath, endpoint);

		if (!result.Success())
		{
			this->LogWarning(
				"Failed to download addon from \"%s\".\n\tStatus: %s\n\tError: %s",
				downloadUrl.c_str(),
				result.Status().c_str(),
				result.Error.c_str()
			);
			return;
		}

		try
		{
			std::filesystem::rename(tmpPath, targetPath);
		}
		catch (...)
		{
			this->LogWarning(
				"Failed to move downloaded addon from \"%s\" to \"%s\".",
				tmpPath.string().c_str(),
				targetPath.string().c_str()
			);
			return;
		}

		this->LogInfo(
			"Successfully installed \"%s\" (0x%08X) to \"%s\".",
			addon.Name.c_str(),
			addon.Signature,
			targetPath.string().c_str()
		);

		this->Loader->NotifyChanges();
	}

	std::vector<LibraryAddon_t> CLibraryMgr::GetLibrary() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		return this->Addons;
	}
}
