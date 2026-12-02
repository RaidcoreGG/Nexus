///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Updater.cpp
/// Description  :  Implementation of the self updater.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Updater.h"

#include <fstream>

#include "Host/GW2/Context.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "Host/GW2/Index/Index.h"
#include "Core/Platform/Common/Path.h"

namespace Raidcore::GW2
{
	/* "#RRGGBB" or "#RRGGBBAA" to 0xRRGGBBAA, 0 if missing or malformed. */
	static uint32_t ParseHexColor(const json& aValue)
	{
		if (!aValue.is_string()) { return 0; }

		std::string hex = aValue.get<std::string>();

		if (!hex.empty() && hex[0] == '#') { hex.erase(0, 1); }

		if (hex.size() != 6 && hex.size() != 8) { return 0; }

		for (char c : hex)
		{
			if (!isxdigit(static_cast<unsigned char>(c))) { return 0; }
		}

		uint32_t value = static_cast<uint32_t>(std::stoul(hex, nullptr, 16));

		return hex.size() == 6 ? (value << 8) | 0xFF : value;
	}

	static SystemMessage_t ParseSystemMessage(const json& aMessage)
	{
		SystemMessage_t msg{};

		if (!aMessage.is_object()) { return msg; }

		if (aMessage.contains("Id") && aMessage["Id"].is_string())     { aMessage["Id"].get_to(msg.Id); }
		if (aMessage.contains("Text") && aMessage["Text"].is_string()) { aMessage["Text"].get_to(msg.Text); }

		if (aMessage.contains("Gradient") && aMessage["Gradient"].is_array() && !aMessage["Gradient"].empty())
		{
			const json& gradient = aMessage["Gradient"];
			msg.GradientFrom = ParseHexColor(gradient.front());
			msg.GradientTo   = ParseHexColor(gradient.back());
		}

		if (aMessage.contains("TextColor"))
		{
			msg.TextColor = ParseHexColor(aMessage["TextColor"]);
		}

		msg.IsDismissible = aMessage.contains("Dismissible") && aMessage["Dismissible"].is_boolean() && aMessage["Dismissible"].get<bool>();

		return msg;
	}

	/* Accepts a single message object or an array of them. Messages without text are dropped. */
	static std::vector<SystemMessage_t> ParseSystemMessages(const json& aMessages)
	{
		std::vector<SystemMessage_t> msgs;

		auto add = [&msgs](const json& aMessage)
		{
			SystemMessage_t msg = ParseSystemMessage(aMessage);

			if (!msg.Text.empty())
			{
				msgs.push_back(msg);
			}
		};

		if (aMessages.is_array())
		{
			for (const json& message : aMessages)
			{
				add(message);
			}
		}
		else
		{
			add(aMessages);
		}

		return msgs;
	}

	CUpdater::CUpdater() : Core::ILogChannel("Updater")
	{
		Clockwork::Schedule(UPDATE_CHECK_INTERVAL, [this](Clockwork::CancellationToken aToken)
		{
			this->Run();
		});
	}

	CUpdater::~CUpdater()
	{
		/* Release the patch mutex, so other instances can update Nexus. */
		if (this->UpdateMutex)
		{
			ReleaseMutex(this->UpdateMutex);
			CloseHandle(this->UpdateMutex);
		}
	}

	bool CUpdater::FetchRemote()
	{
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
			return false;
		}

		json versionJSON = result.ContentJSON();

		if (versionJSON.is_null())
		{
			this->LogWarning("Failed to fetch Nexus version. Response is not valid JSON.\n\tResponse: %.512s", result.Content.c_str());
			return false;
		}

		/* Extract the version. */
		if (versionJSON["Major"].is_null() ||
			versionJSON["Minor"].is_null() ||
			versionJSON["Build"].is_null() ||
			versionJSON["Revision"].is_null())
		{
			this->LogWarning("Failed to fetch Nexus version. Incomplete version info.\n\tResponse: %.512s", result.Content.c_str());
			return false;
		}

		Core::Version_t remoteVersion{};
		versionJSON["Major"].get_to(remoteVersion.Major);
		versionJSON["Minor"].get_to(remoteVersion.Minor);
		versionJSON["Build"].get_to(remoteVersion.Build);
		versionJSON["Revision"].get_to(remoteVersion.Revision);

		std::string changelog;

		if (versionJSON["Changelog"].is_string())
		{
			versionJSON["Changelog"].get_to(changelog);
		}

		std::vector<SystemMessage_t> msgs = versionJSON.contains("SystemMessage") ? ParseSystemMessages(versionJSON["SystemMessage"]) : std::vector<SystemMessage_t>{};

		/* A message removed from the API disappears with the next check. */
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		this->RemoteVersion = remoteVersion;
		this->Changelog     = changelog;
		this->Messages      = msgs;

		return true;
	}

	Core::Version_t CUpdater::GetRemoteVersion()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		return this->RemoteVersion;
	}

	bool CUpdater::IsUpdateAvailable()
	{
		return this->GetRemoteVersion() > GW2::CContext::GetContext()->GetVersion();
	}

	std::string CUpdater::GetChangelog()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		return this->Changelog;
	}

	std::vector<SystemMessage_t> CUpdater::GetSystemMessages()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);

#ifdef _DEBUG
		this->PollPreview();

		if (!this->PreviewMessages.empty())
		{
			return this->PreviewMessages;
		}
#endif

		return this->Messages;
	}

#ifdef _DEBUG
	void CUpdater::PollPreview()
	{
		auto now = std::chrono::steady_clock::now();

		if (now - this->PreviewLastPoll < std::chrono::seconds(1)) { return; }

		this->PreviewLastPoll = now;

		std::filesystem::path path = GW2::Index(GW2::EPath::DIR_NEXUS) / "SystemMessagePreview.json";

		std::error_code ec;
		std::filesystem::file_time_type writeTime = std::filesystem::last_write_time(path, ec);

		if (ec)
		{
			this->PreviewMessages.clear();
			this->PreviewWriteTime = {};
			return;
		}

		if (writeTime == this->PreviewWriteTime) { return; }

		this->PreviewWriteTime = writeTime;

		std::ifstream file(path);
		json previewJSON = json::parse(file, nullptr, false);

		/* Accepts the message object itself or a whole /nexusversion response. */
		if (previewJSON.is_object() && previewJSON.contains("SystemMessage"))
		{
			previewJSON = previewJSON["SystemMessage"];
		}

		this->PreviewMessages = ParseSystemMessages(previewJSON);

		if (!this->PreviewMessages.empty())
		{
			this->LogInfo("Showing the system message preview file.");
		}
		else
		{
			this->LogWarning("System message preview file has no text or is not valid JSON.");
		}
	}
#endif

	bool CUpdater::CreatePatchMutex()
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

			return false;
		}

		return true;
	}

	void CUpdater::CleanupUpdateFiles()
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

	bool CUpdater::DownloadUpdate()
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

	bool CUpdater::InstallUpdate(const Core::Version_t& aCurrent, const Core::Version_t& aRemote)
	{
		/* These paths in theory should be protected by the mutex, but we safeguard them anyway. */
		this->CleanupUpdateFiles();

		/* Downloads the update to d3d11.dll.update. */
		if (!this->DownloadUpdate())
		{
			this->LogWarning("Nexus update failed: Could not download the update. (Current: %s) (Remote: %s)", aCurrent.string().c_str(), aRemote.string().c_str());
			return false;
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
			return false;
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
				return false;
			}

			return false;
		}

		this->LogInfo(
			"Successfully updated Nexus. Restart required to take effect. (Current: %s) (Remote: %s)",
			aCurrent.string().c_str(),
			aRemote.string().c_str()
		);

		return true;
	}

	void CUpdater::Run()
	{
		/* A check that takes longer than the interval must not overlap the next one. */
		std::unique_lock<std::mutex> runLock(this->RunMutex, std::try_to_lock);

		if (!runLock.owns_lock()) { return; }

		bool isFirstCheck = !this->HasChecked;
		this->HasChecked  = true;

		const Core::Version_t& currentVersion = GW2::CContext::GetContext()->GetVersion();

		/* The first client takes the patch mutex at startup and clears the files of the last update. */
		if (isFirstCheck && this->CreatePatchMutex())
		{
			this->CleanupUpdateFiles();
		}

		/* Every client fetches, so all of them have the changelog and the system message. */
		if (!this->FetchRemote())
		{
			this->LogWarning("Update check failed: Remote version unknown. (Current: %s)", currentVersion.string().c_str());
			return;
		}

		Core::Version_t remoteVersion = this->GetRemoteVersion();

		/* Already installed this session, waiting for the restart. */
		Core::Version_t baseline = this->InstalledVersion > currentVersion ? this->InstalledVersion : currentVersion;

		if (remoteVersion <= baseline)
		{
			if (isFirstCheck && remoteVersion < currentVersion)
			{
				this->LogInfo(
					"Installed Build of Nexus is more up-to-date than remote. (Current: %s) (Remote: %s)",
					currentVersion.string().c_str(),
					remoteVersion.string().c_str()
				);
			}
			else if (isFirstCheck)
			{
				this->LogInfo("Installed Build of Nexus is up-to-date. (Current: %s) (Remote: %s)", currentVersion.string().c_str(), remoteVersion.string().c_str());
			}

			return;
		}

		this->LogInfo(
			"Update available. (Current: %s) (Remote: %s)",
			currentVersion.string().c_str(),
			remoteVersion.string().c_str()
		);

		/* Only the client holding the patch mutex patches. Retried each check, so another client takes over once it closes. */
		if (!this->UpdateMutex && !this->CreatePatchMutex())
		{
			this->LogInfo("Cannot patch Nexus, mutex locked.");
			return;
		}

		if (this->InstallUpdate(currentVersion, remoteVersion))
		{
			this->InstalledVersion = remoteVersion;
			this->NotifySelfUpdated();
		}
	}
}
