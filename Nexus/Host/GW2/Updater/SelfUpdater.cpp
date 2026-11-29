///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  SelfUpdater.cpp
/// Description  :  Implementation of the self updater.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "SelfUpdater.h"

#include "Host/GW2/Context.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Host/GW2/Index/Index.h"
#include "Core/Platform/Common/Path.h"

namespace Raidcore::GW2
{
	CSelfUpdater::CSelfUpdater() : Core::ILogChannel("Updater")
	{
		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [this](Clockwork::CancellationToken aToken)
		{
			this->Run();
		});
	}

	CSelfUpdater::~CSelfUpdater()
	{
		/* Release the patch mutex, so other instances can update Nexus. */
		if (this->UpdateMutex)
		{
			ReleaseMutex(this->UpdateMutex);
			CloseHandle(this->UpdateMutex);
		}
	}

	const Core::Version_t& CSelfUpdater::GetRemoteVersion()
	{
		if (this->RemoteVersion != Core::Version_t{})
		{
			return this->RemoteVersion;
		}

		/* The client is not dependency injected, as we only create it on demand. */
		Services::CHttpClient* raidcoreapi = GW2::CContext::GetContext()->GetHttpClient("https://api.raidcore.gg");

		/* Request version info, bypass cache. */
		Services::HttpResponse_t result = raidcoreapi->Get("/nexusversion", "", 0);

		if (!result.Success())
		{
			this->LogWarning(
				"Failed to fetch Nexus version.\n\tError: %s",
				result.Error.c_str()
			);
			return this->RemoteVersion;
		}

		json versionJSON = result.ContentJSON();

		if (versionJSON.is_null())
		{
			this->LogWarning("Failed to fetch Nexus version. Response is not valid JSON.\n\tResponse: %.512s", result.Content.c_str());
			return this->RemoteVersion;
		}

		/* Extract the version. */
		if (versionJSON["Major"].is_null() ||
			versionJSON["Minor"].is_null() ||
			versionJSON["Build"].is_null() ||
			versionJSON["Revision"].is_null())
		{
			this->LogWarning("Failed to fetch Nexus version. Incomplete version info.\n\tResponse: %.512s", result.Content.c_str());
			return this->RemoteVersion;
		}

		versionJSON["Major"].get_to(this->RemoteVersion.Major);
		versionJSON["Minor"].get_to(this->RemoteVersion.Minor);
		versionJSON["Build"].get_to(this->RemoteVersion.Build);
		versionJSON["Revision"].get_to(this->RemoteVersion.Revision);

		/* Store the changelog. */
		if (!versionJSON["Changelog"].is_null())
		{
			versionJSON["Changelog"].get_to(this->Changelog);
		}

		return this->RemoteVersion;
	}

	bool CSelfUpdater::IsUpdateAvailable()
	{
		return this->RemoteVersion > GW2::CContext::GetContext()->GetVersion();
	}

	const std::string& CSelfUpdater::GetChangelog()
	{
		return this->Changelog;
	}

	bool CSelfUpdater::CreatePatchMutex()
	{
		/* System-wide mutex to protect updates during multiboxing. */
		this->UpdateMutex = CreateMutexA(0, true, "RCGG-Mutex-Patch-Nexus");

		/* If it exists, a handle to it is returned, but last error is set. */
		if (GetLastError() == ERROR_ALREADY_EXISTS)
		{
			/* Close the handle, we don't control it. */
			if (this->UpdateMutex)
			{
				CloseHandle(this->UpdateMutex);
				this->UpdateMutex = NULL;
			}

			this->LogInfo("Cannot patch Nexus, mutex locked.");
			return false;
		}

		return true;
	}

	void CSelfUpdater::CleanupUpdateFiles()
	{
		/* Ensure .dll.old path is not claimed. */
		if (std::filesystem::exists(GW2::Index(GW2::EPath::NexusDLL_Old)))
		{
			try
			{
				std::filesystem::remove(GW2::Index(GW2::EPath::NexusDLL_Old));
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				std::filesystem::path fallback = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_TEMP) / "d3d11.dll.old");
				std::filesystem::rename(GW2::Index(GW2::EPath::NexusDLL_Old), fallback);

				this->LogWarning(
					"Couldn't remove \"%s\". Renamed to \"%s\".",
					GW2::Index(GW2::EPath::NexusDLL_Old).string().c_str(),
					fallback.string().c_str()
				);
			}
		}

		/* Ensure .dll.update path is not claimed. */
		if (std::filesystem::exists(GW2::Index(GW2::EPath::NexusDLL_Update)))
		{
			try
			{
				std::filesystem::remove(GW2::Index(GW2::EPath::NexusDLL_Update));
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				std::filesystem::path fallback = Core::GetUnusedPath(GW2::Index(GW2::EPath::DIR_TEMP) / "d3d11.dll.update");
				std::filesystem::rename(GW2::Index(GW2::EPath::NexusDLL_Update), fallback);

				this->LogWarning(
					"Couldn't remove \"%s\". Renamed to \"%s\".",
					GW2::Index(GW2::EPath::NexusDLL_Update).string().c_str(),
					fallback.string().c_str()
				);
			}
		}
	}

	bool CSelfUpdater::DownloadUpdate()
	{
		Services::CHttpClient* githubclient = GW2::CContext::GetContext()->GetHttpClient("https://github.com", /*disablecache=*/ true);

		Services::HttpResponse_t ghresult = githubclient->Download(
			GW2::Index(GW2::EPath::NexusDLL_Update),
			"/RaidcoreGG/Nexus/releases/latest/download/d3d11.dll"
		);

		if (ghresult.Success())
		{
			return true;
		}

		this->LogWarning(
			"Failed to download Nexus update from GitHub.\n\tError: %s",
			ghresult.Error.c_str()
		);

		Services::CHttpClient* raidcoreapi = GW2::CContext::GetContext()->GetHttpClient("https://api.raidcore.gg");

		Services::HttpResponse_t fbresult = raidcoreapi->Download(
			GW2::Index(GW2::EPath::NexusDLL_Update),
			"/d3d11.dll"
		);

		if (fbresult.Success())
		{
			return true;
		}

		this->LogWarning(
			"Failed to download Nexus update from fallback. (Raidcore API)\n\tError: %s",
			fbresult.Error.c_str()
		);

		return false;
	}

	void CSelfUpdater::Run()
	{
		GW2::CContext* ctx = GW2::CContext::GetContext();

		/* If the mutex creation failed, this is a nth game client instance, not the first. */
		if (this->CreatePatchMutex() == false)
		{
			return;
		}

		/* Update check and perform logic below. */
		const Core::Version_t& currentVersion = ctx->GetVersion();

		/* These paths in theory should be protected by the mutex, but we safeguard them anyway. */
		this->CleanupUpdateFiles();

		/* Fetch the version and store it in the private member field. */
		this->GetRemoteVersion();

		if (this->RemoteVersion == Core::Version_t{})
		{
			this->LogWarning("Update check failed: Remote version unknown. (Current: %s)", currentVersion.string().c_str());
			return;
		}

		if (this->RemoteVersion > currentVersion)
		{
			this->LogInfo(
				"Update available. (Current: %s) (Remote: %s)",
				currentVersion.string().c_str(),
				this->RemoteVersion.string().c_str()
			);

			/* Downloads the update to d3d11.dll.update. */
			if (!this->DownloadUpdate())
			{
				this->LogWarning("Nexus update failed: Could not download the update. (Current: %s) (Remote: %s)", currentVersion.string().c_str(), this->RemoteVersion.string().c_str());
				return;
			}

			/* Try renaming .dll to .dll.old. */
			try
			{
				std::filesystem::rename(GW2::Index(GW2::EPath::NexusDLL), GW2::Index(GW2::EPath::NexusDLL_Old));
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				this->LogWarning(
					"Nexus update failed: Couldn't move \"%s\" to \"%s\".",
					GW2::Index(GW2::EPath::NexusDLL).string().c_str(),
					GW2::Index(GW2::EPath::NexusDLL_Old).string().c_str()
				);
				return;
			}

			/* Try renaming .dll.update to .dll. */
			try
			{
				std::filesystem::rename(GW2::Index(GW2::EPath::NexusDLL_Update), GW2::Index(GW2::EPath::NexusDLL));
			}
			catch (std::filesystem::filesystem_error fErr)
			{
				this->LogWarning(
					"Nexus update failed: Couldn't move \"%s\" to \"%s\".",
					GW2::Index(GW2::EPath::NexusDLL_Update).string().c_str(),
					GW2::Index(GW2::EPath::NexusDLL).string().c_str()
				);

				/* Try reverting .dll.old to .dll. */
				try
				{
					std::filesystem::rename(GW2::Index(GW2::EPath::NexusDLL_Old), GW2::Index(GW2::EPath::NexusDLL));
				}
				catch (std::filesystem::filesystem_error fErr)
				{
					this->LogWarning(
						"Nexus update failed: Couldn't move \"%s\" to \"%s\".",
						GW2::Index(GW2::EPath::NexusDLL_Old).string().c_str(),
						GW2::Index(GW2::EPath::NexusDLL).string().c_str()
					);
					return;
				}

				return;
			}

			this->LogInfo(
				"Successfully updated Nexus. Restart required to take effect. (Current: %s) (Remote: %s)",
				currentVersion.string().c_str(),
				this->RemoteVersion.string().c_str()
			);
			return;
		}

		if (this->RemoteVersion < currentVersion)
		{
			this->LogInfo(
				"Installed Build of Nexus is more up-to-date than remote. (Current: %s) (Remote: %s)",
				currentVersion.string().c_str(),
				this->RemoteVersion.string().c_str()
			);
			return;
		}

		this->LogInfo("Installed Build of Nexus is up-to-date. (Current: %s) (Remote: %s)", currentVersion.string().c_str(), this->RemoteVersion.string().c_str());
	}
}
