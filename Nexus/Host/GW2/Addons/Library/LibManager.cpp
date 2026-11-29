///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibManager.cpp
/// Description  :  Manager for available addon libraries.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "LibManager.h"

#include <algorithm>

#include "Core/Platform/Common/Crypt.h"
#include "Core/Platform/Common/Path.h"
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "Host/GW2/Addons/AddEnum.h"
#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"
#include "Services/Async/Clockwork/Clockwork.h"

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
		std::vector<std::pair<std::string, Services::CHttpClient*>> sources;
		std::string categorySource;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);
			sources.assign(this->Sources.begin(), this->Sources.end());
			categorySource = this->CategorySource;
		}

		std::vector<LibraryAddon_t> addons;
		std::unordered_set<uint32_t> listed;

		for (auto& [url, client] : sources)
		{
			Services::HttpResponse_t result = client->Get(Core::Url::GetEndpoint(url));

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

			json libJSON = result.ContentJSON();

			if (!libJSON.is_array())
			{
				this->LogWarning("\"%s\" does not conform to library specification.", url.c_str());
				continue;
			}

			for (const json& addonJSON : libJSON)
			{
				LibraryAddon_t addon(addonJSON);

				if (listed.insert(addon.Signature).second)
				{
					addons.push_back(std::move(addon));
				}
			}
		}

		std::vector<LibraryCategory_t> categories;

		if (!categorySource.empty())
		{
			Services::CHttpClient* client = GW2::CContext::GetContext()->GetHttpClient(categorySource);
			Services::HttpResponse_t result = client->Get(Core::Url::GetEndpoint(categorySource));
			json categoriesJSON = result.Success() ? result.ContentJSON() : json{};

			if (categoriesJSON.is_array())
			{
				for (const json& categoryJSON : categoriesJSON)
				{
					categories.emplace_back(categoryJSON);
				}
			}
			else
			{
				this->LogWarning("Failed to fetch addon categories from \"%s\".", categorySource.c_str());
			}
		}

		const std::lock_guard<std::mutex> lock(this->Mutex);
		this->Addons     = std::move(addons);
		this->Categories = std::move(categories);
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

	void CLibraryMgr::SetCategorySource(std::string aURL)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);
		this->CategorySource = aURL;
	}

	void CLibraryMgr::Install(const std::vector<uint32_t>& aSignatures)
	{
		std::vector<LibraryAddon_t> queue;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			for (uint32_t sig : aSignatures)
			{
				if (this->Installing.contains(sig)) { continue; }
				if (this->Loader->IsTrackedSafe(sig)) { continue; }

				auto it = std::find_if(this->Addons.begin(), this->Addons.end(), [sig](const LibraryAddon_t& aAddon) {
					return aAddon.Signature == sig && !aAddon.IsArcDpsExtension();
				});

				if (it == this->Addons.end())
				{
					this->LogWarning("Cannot install 0x%08X: not listed in the library.", sig);
					continue;
				}

				this->Installing.insert(sig);
				queue.push_back(*it);
			}
		}

		if (queue.empty()) { return; }

		Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [this, queue](Clockwork::CancellationToken aToken)
		{
			bool installedAny = false;

			for (const LibraryAddon_t& addon : queue)
			{
				installedAny |= this->InstallInternal(addon);

				const std::lock_guard<std::mutex> lock(this->Mutex);
				this->Installing.erase(addon.Signature);
			}

			if (installedAny)
			{
				this->Loader->NotifyChanges();
			}
		});
	}

	bool CLibraryMgr::IsInstalling(uint32_t aSignature) const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		return this->Installing.contains(aSignature);
	}

	std::vector<LibraryAddon_t> CLibraryMgr::GetLibrary() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		std::vector<LibraryAddon_t> result;
		std::copy_if(this->Addons.begin(), this->Addons.end(), std::back_inserter(result), [](const LibraryAddon_t& aAddon) {
			return !aAddon.IsArcDpsExtension();
		});

		return result;
	}

	std::vector<LibraryAddon_t> CLibraryMgr::GetExtensions(uint32_t aParentSignature) const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		std::vector<LibraryAddon_t> result;
		std::copy_if(this->Addons.begin(), this->Addons.end(), std::back_inserter(result), [aParentSignature](const LibraryAddon_t& aAddon) {
			return aAddon.Parent == aParentSignature;
		});

		return result;
	}

	std::vector<LibraryCategory_t> CLibraryMgr::GetCategories() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		return this->Categories;
	}

	bool CLibraryMgr::InstallInternal(const LibraryAddon_t& aAddon)
	{
		LibraryRelease_t release{};

		if (aAddon.HasRelease)
		{
			release = aAddon.LatestRelease;
		}
		else if (Core::Str::Contains(aAddon.DownloadURL, "https://github.com"))
		{
			if (!this->ResolveGitHubRelease(aAddon, release))
			{
				return false;
			}
		}
		else
		{
			release.DownloadURL = aAddon.DownloadURL;
		}

		std::string filename = aAddon.FriendlyFilename;

		if (filename.empty())
		{
			filename = release.FileName;
		}

		if (filename.empty())
		{
			filename = Core::Str::Normalize(aAddon.Name) + ".dll";
		}

		std::filesystem::path tmpPath    = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_TEMP) / filename);
		std::filesystem::path targetPath = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_ADDONS) / filename);

		Services::CHttpClient* client = GW2::CContext::GetContext()->GetHttpClient(release.DownloadURL, /*disablecache=*/ true);

		Services::HttpResponse_t result = client->Download(tmpPath, Core::Url::GetEndpoint(release.DownloadURL));

		if (!result.Success())
		{
			this->LogWarning(
				"Failed to download addon from \"%s\".\n\tStatus: %s\n\tError: %s",
				release.DownloadURL.c_str(),
				result.Status().c_str(),
				result.Error.c_str()
			);
			return false;
		}

		auto discard = [&](const char* aReason)
		{
			this->LogWarning("Discarded download of \"%s\" (0x%08X): %s", aAddon.Name.c_str(), aAddon.Signature, aReason);

			try
			{
				std::filesystem::remove(tmpPath);
			}
			catch (...) {}

			return false;
		};

		if (release.Size > 0)
		{
			std::error_code ec;
			uintmax_t size = std::filesystem::file_size(tmpPath, ec);

			if (ec || size != static_cast<uintmax_t>(release.Size))
			{
				return discard("Size does not match the library release.");
			}
		}

		if (!release.SHA256.empty() && Core::Crypt::ToHex(Core::Crypt::SHA256FromFile(tmpPath)) != release.SHA256)
		{
			return discard("SHA-256 does not match the library release.");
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
			return false;
		}

		this->LogInfo(
			"Successfully installed \"%s\" (0x%08X) %s to \"%s\".",
			aAddon.Name.c_str(),
			aAddon.Signature,
			release.Tag.c_str(),
			targetPath.string().c_str()
		);

		return true;
	}

	bool CLibraryMgr::ResolveGitHubRelease(const LibraryAddon_t& aAddon, LibraryRelease_t& aOutRelease)
	{
		const std::string& repoUrl = aAddon.DownloadURL;

		Services::CHttpClient* ghapiclient = GW2::CContext::GetContext()->GetHttpClient("https://api.github.com");

		Services::HttpResponse_t result = ghapiclient->Get("/repos" + Core::Url::GetEndpoint(repoUrl) + "/releases/latest");

		if (!result.Success())
		{
			this->LogWarning(
				"Failed to resolve addon download URL for \"%s\".\n\tStatus: %s\n\tError: %s",
				repoUrl.c_str(),
				result.Status().c_str(),
				result.Error.c_str()
			);
			return false;
		}

		json releaseJSON = result.ContentJSON();

		if (!releaseJSON.is_object() || !releaseJSON.contains("assets") || !releaseJSON["assets"].is_array())
		{
			this->LogWarning("\"%s\" had no assets when resolving.", repoUrl.c_str());
			return false;
		}

		for (const json& asset : releaseJSON["assets"])
		{
			if (!asset.is_object()) { continue; }

			std::string name = asset.value("name", "");
			std::string url  = asset.value("browser_download_url", "");

			if (url.empty() || !Core::HasExtension(name, ".dll")) { continue; }

			aOutRelease.Tag         = releaseJSON.value("tag_name", "");
			aOutRelease.FileName    = name;
			aOutRelease.DownloadURL = url;
			return true;
		}

		this->LogWarning("No asset found for \"%s\".", repoUrl.c_str());
		return false;
	}
}
