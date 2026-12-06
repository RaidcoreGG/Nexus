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
#include "Core/Platform/Common/Crypt.h"
#include "Core/Basics/Str.h"
#include "Core/Networking/Url.h"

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

		if (aMessage.contains("id") && aMessage["id"].is_string())     { aMessage["id"].get_to(msg.Id); }
		if (aMessage.contains("text") && aMessage["text"].is_string()) { aMessage["text"].get_to(msg.Text); }

		if (aMessage.contains("gradient") && aMessage["gradient"].is_array() && !aMessage["gradient"].empty())
		{
			const json& gradient = aMessage["gradient"];
			msg.GradientFrom = ParseHexColor(gradient.front());
			msg.GradientTo   = ParseHexColor(gradient.back());
		}

		if (aMessage.contains("text_color"))
		{
			msg.TextColor = ParseHexColor(aMessage["text_color"]);
		}

		msg.IsDismissible = aMessage.contains("dismissible") && aMessage["dismissible"].is_boolean() && aMessage["dismissible"].get<bool>();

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

	/* Returns false if the release has no complete version. */
	static bool ParseRelease(const json& aRelease, NexusRelease_t& aOut)
	{
		if (!aRelease.is_object()) { return false; }

		for (const char* key : { "major", "minor", "build", "revision" })
		{
			if (!aRelease.contains(key) || !aRelease[key].is_number_integer()) { return false; }
		}

		aRelease["major"].get_to(aOut.Version.Major);
		aRelease["minor"].get_to(aOut.Version.Minor);
		aRelease["build"].get_to(aOut.Version.Build);
		aRelease["revision"].get_to(aOut.Version.Revision);

		if (aRelease.contains("changelog") && aRelease["changelog"].is_string())       { aRelease["changelog"].get_to(aOut.Changelog); }
		if (aRelease.contains("download_url") && aRelease["download_url"].is_string()) { aRelease["download_url"].get_to(aOut.DownloadURL); }
		if (aRelease.contains("size") && aRelease["size"].is_number_integer())         { aRelease["size"].get_to(aOut.Size); }
		if (aRelease.contains("sha256") && aRelease["sha256"].is_string())             { aOut.SHA256 = Core::Str::ToLower(aRelease["sha256"].get<std::string>()); }

		return true;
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
		Services::HttpResponse_t result = raidcoreapi->Get("/gw2/nexus", "", 0);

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

		NexusRelease_t release{};

		if (!versionJSON.is_object() || !versionJSON.contains("latest_release") || !ParseRelease(versionJSON["latest_release"], release))
		{
			this->LogWarning("Failed to fetch Nexus version. Incomplete version info.\n\tResponse: %.512s", result.Content.c_str());
			return false;
		}

		NexusRelease_t prerelease{};

		if (this->AllowPrereleases.Get()
			&& versionJSON.contains("latest_prerelease")
			&& ParseRelease(versionJSON["latest_prerelease"], prerelease)
			&& prerelease.Version > release.Version)
		{
			prerelease.IsPrerelease = true;
			release = prerelease;
		}

		std::vector<SystemMessage_t> msgs = versionJSON.contains("system_messages") ? ParseSystemMessages(versionJSON["system_messages"]) : std::vector<SystemMessage_t>{};

		/* A message removed from the API disappears with the next check. */
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		this->Remote   = release;
		this->Messages = msgs;

		return true;
	}

	NexusRelease_t CUpdater::GetRemote()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		return this->Remote;
	}

	Core::Version_t CUpdater::GetRemoteVersion()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		return this->Remote.Version;
	}

	bool CUpdater::IsUpdateAvailable()
	{
		return this->GetRemoteVersion() > GW2::CContext::GetContext()->GetVersion();
	}

	std::string CUpdater::GetChangelog()
	{
		const std::lock_guard<std::mutex> lock(this->RemoteMutex);
		return this->Remote.Changelog;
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

		/* Accepts the message object itself or a whole /gw2/nexus response. */
		if (previewJSON.is_object() && previewJSON.contains("system_messages"))
		{
			previewJSON = previewJSON["system_messages"];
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

	bool CUpdater::DownloadUpdate(const NexusRelease_t& aRelease)
	{
		const std::filesystem::path& target = GW2::Index(GW2::EPath::NexusDLL_Update);

		if (!aRelease.DownloadURL.empty())
		{
			Services::CHttpClient* client = GW2::CContext::GetContext()->GetHttpClient(aRelease.DownloadURL, /*disablecache=*/ true);

			Services::HttpResponse_t result = client->Download(target, Core::Url::GetEndpoint(aRelease.DownloadURL));

			if (!result.Success())
			{
				this->LogWarning(
					"Failed to download Nexus update from \"%s\".\n\tError: %s",
					aRelease.DownloadURL.c_str(),
					result.Error.c_str()
				);
			}
			else
			{
				std::error_code ec;
				uintmax_t actualSize = std::filesystem::file_size(target, ec);
				bool sizeMismatch = aRelease.Size > 0 && (ec || actualSize != static_cast<uintmax_t>(aRelease.Size));
				std::string actualSHA256 = !sizeMismatch && !aRelease.SHA256.empty()
					? Core::Crypt::ToHex(Core::Crypt::SHA256FromFile(target))
					: "";
				bool hashMismatch = !actualSHA256.empty() && actualSHA256 != aRelease.SHA256;

				if (!sizeMismatch && !hashMismatch)
				{
					return true;
				}

				this->LogWarning(
					"Download of \"%s\" does not match the listed release.\n\tSize: expected %lld, got %llu\n\tSHA256: expected %s, got %s",
					aRelease.DownloadURL.c_str(),
					aRelease.Size,
					ec ? 0ull : static_cast<unsigned long long>(actualSize),
					aRelease.SHA256.empty() ? "(none)" : aRelease.SHA256.c_str(),
					actualSHA256.empty() ? "(not checked)" : actualSHA256.c_str()
				);

				std::filesystem::remove(target, ec);
			}

			/* The fallbacks only serve the stable release. */
			if (aRelease.IsPrerelease)
			{
				return false;
			}
		}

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

		return false;
	}

	bool CUpdater::InstallUpdate(const Core::Version_t& aCurrent, const NexusRelease_t& aRelease)
	{
		const Core::Version_t& aRemote = aRelease.Version;

		/* These paths in theory should be protected by the mutex, but we safeguard them anyway. */
		this->CleanupUpdateFiles();

		/* Downloads the update to d3d11.dll.update. */
		if (!this->DownloadUpdate(aRelease))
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

		NexusRelease_t  remote        = this->GetRemote();
		Core::Version_t remoteVersion = remote.Version;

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
			"Update available. (Current: %s) (Remote: %s%s)",
			currentVersion.string().c_str(),
			remoteVersion.string().c_str(),
			remote.IsPrerelease ? ", prerelease" : ""
		);

		/* Only the client holding the patch mutex patches. Retried each check, so another client takes over once it closes. */
		if (!this->UpdateMutex && !this->CreatePatchMutex())
		{
			this->LogInfo("Cannot patch Nexus, mutex locked.");
			return;
		}

		if (this->InstallUpdate(currentVersion, remote))
		{
			this->InstalledVersion = remoteVersion;
			this->NotifySelfUpdated();
		}
	}

	void CUpdater::CheckSoon()
	{
		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [this](Clockwork::CancellationToken aToken)
		{
			this->Run();
		});
	}
}
