///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Updater.h
/// Description  :  Implementation of the self updater.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>
#include <windows.h>

#include "Core/Versioning/Version.h"
#include "Core/Logging/LogChannel.h"
#include "Engine/Networking/HttpClientPool.h"
#include "Engine/Runtime/Paths.h"
#include "Services/Preferences/PrefSetting.h"
#include "UpdNotify.h"

namespace Raidcore::GW2
{
	/* An update released during a long session is then installed for the next start. */
	constexpr std::chrono::minutes UPDATE_CHECK_INTERVAL{ 30 };

	///----------------------------------------------------------------------------------------------------
	/// SystemMessage_t Struct
	/// 	Message of the day from the version endpoint. Colors are 0xRRGGBBAA, 0 when not given.
	///----------------------------------------------------------------------------------------------------
	struct SystemMessage_t
	{
		std::string Id;
		std::string Text;
		uint32_t    GradientFrom;
		uint32_t    GradientTo;
		uint32_t    TextColor;
		bool        IsDismissible;
	};

	///----------------------------------------------------------------------------------------------------
	/// NexusRelease_t Struct
	/// 	A release of one channel from the version endpoint.
	///----------------------------------------------------------------------------------------------------
	struct NexusRelease_t
	{
		Core::Version_t Version     {};
		std::string     Changelog   {};
		std::string     DownloadURL {};
		int64_t         Size        {};
		std::string     SHA256      {};      /* Lowercase hex, empty if unknown. */
		bool            IsPrerelease{};
	};

	///----------------------------------------------------------------------------------------------------
	/// CUpdater Class
	///----------------------------------------------------------------------------------------------------
	class CUpdater : public Core::ILogChannel, public IUpdateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUpdater(const Engine::CPaths* aPaths, Engine::CHttpClientPool* aHttpClients);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CUpdater();

		///----------------------------------------------------------------------------------------------------
		/// GetRemoteVersion:
		/// 	Gets the latest available version of the last check.
		///----------------------------------------------------------------------------------------------------
		Core::Version_t GetRemoteVersion();

		///----------------------------------------------------------------------------------------------------
		/// IsUpdateAvailable:
		/// 	Returns true if current version is outdated.
		///----------------------------------------------------------------------------------------------------
		bool IsUpdateAvailable();

		///----------------------------------------------------------------------------------------------------
		/// GetChangelog:
		/// 	Returns the changelog of the last check.
		///----------------------------------------------------------------------------------------------------
		std::string GetChangelog();

		///----------------------------------------------------------------------------------------------------
		/// GetSystemMessages:
		/// 	Returns the current system messages.
		/// 	In debug builds a local preview file (SystemMessagePreview.json in the Nexus folder) takes precedence.
		///----------------------------------------------------------------------------------------------------
		std::vector<SystemMessage_t> GetSystemMessages();

		/* Updates to the prerelease channel while it is newer than the stable release. A change is checked right away. */
		Services::CSetting<bool> AllowPrereleases{ "NexusAllowPrereleases", false, [this](const bool&) { this->CheckSoon(); } };

		private:
		const Engine::CPaths*        Paths           = nullptr;
		Engine::CHttpClientPool*     HttpClients     = nullptr;
		std::filesystem::path        Module;
		std::filesystem::path        ModuleUpdate;
		std::filesystem::path        ModuleOld;

		/* Guards the remote state, written by the check and read by the UI. */
		std::mutex                   RemoteMutex     {};
		NexusRelease_t               Remote          {};
		std::vector<SystemMessage_t> Messages        {};

#ifdef _DEBUG
		/* The local preview, guarded by RemoteMutex and polled from GetSystemMessages. */
		std::vector<SystemMessage_t>          PreviewMessages {};
		std::filesystem::file_time_type       PreviewWriteTime{};
		std::chrono::steady_clock::time_point PreviewLastPoll {};

		///----------------------------------------------------------------------------------------------------
		/// PollPreview:
		/// 	Reloads the preview file when it changed, at most once per second. RemoteMutex must be held.
		///----------------------------------------------------------------------------------------------------
		void PollPreview();
#endif

		/* Only touched by the check, which never overlaps itself. */
		std::mutex                RunMutex        {};
		HANDLE                    UpdateMutex     {};
		Core::Version_t           InstalledVersion{};
		bool                      HasChecked      {};

		///----------------------------------------------------------------------------------------------------
		/// FetchRemote:
		/// 	Fetches the version info, changelog and system message. Returns false on failure.
		///----------------------------------------------------------------------------------------------------
		bool FetchRemote();

		///----------------------------------------------------------------------------------------------------
		/// GetRemote:
		/// 	Returns the release of the last check to update to.
		///----------------------------------------------------------------------------------------------------
		NexusRelease_t GetRemote();

		///----------------------------------------------------------------------------------------------------
		/// InstallUpdate:
		/// 	Downloads the update and swaps the dll, active on the next start. Returns true on success.
		///----------------------------------------------------------------------------------------------------
		bool InstallUpdate(const Core::Version_t& aCurrent, const NexusRelease_t& aRemote);

		///----------------------------------------------------------------------------------------------------
		/// CreatePatchMutex:
		/// 	Creates the system-wide mutex that locks the dll file.
		/// 	Returns true on success, false on failure.
		/// 	If the creation fails, no patch should be performed.
		///----------------------------------------------------------------------------------------------------
		bool CreatePatchMutex();

		///----------------------------------------------------------------------------------------------------
		/// CleanupUpdateFiles:
		/// 	Ensures d3d11.dll.old and d3d11.dll.update are usable.
		///----------------------------------------------------------------------------------------------------
		void CleanupUpdateFiles();

		///----------------------------------------------------------------------------------------------------
		/// DownloadUpdate:
		/// 	Downloads the release to d3d11.dll.update and checks its size and hash.
		/// 	Returns true if the update downloaded successfully.
		///----------------------------------------------------------------------------------------------------
		bool DownloadUpdate(const NexusRelease_t& aRelease);

		///----------------------------------------------------------------------------------------------------
		/// Run:
		/// 	Checks if an update is available and installs it, if this client holds the patch mutex.
		///----------------------------------------------------------------------------------------------------
		void Run();

		///----------------------------------------------------------------------------------------------------
		/// CheckSoon:
		/// 	Queues a check outside the schedule.
		///----------------------------------------------------------------------------------------------------
		void CheckSoon();
	};
}
