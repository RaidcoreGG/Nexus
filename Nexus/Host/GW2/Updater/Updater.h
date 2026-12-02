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
#include <windows.h>

#include "Core/Versioning/Version.h"
#include "Core/Logging/LogChannel.h"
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
	/// CUpdater Class
	///----------------------------------------------------------------------------------------------------
	class CUpdater : public Core::ILogChannel, public IUpdateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUpdater();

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
		/// GetSystemMessage:
		/// 	Copies the current system message into aOutMessage. Returns false if there is none.
		/// 	In debug builds a local preview file (SystemMessagePreview.json in the Nexus folder) takes precedence.
		///----------------------------------------------------------------------------------------------------
		bool GetSystemMessage(SystemMessage_t& aOutMessage);

		private:
		/* Guards the remote state, written by the check and read by the UI. */
		std::mutex                RemoteMutex     {};
		Core::Version_t           RemoteVersion   {};
		std::string               Changelog       {};
		SystemMessage_t           Message         {};
		bool                      HasMessage      {};

#ifdef _DEBUG
		/* The local preview, guarded by RemoteMutex and polled from GetSystemMessage. */
		SystemMessage_t                       PreviewMessage  {};
		bool                                  HasPreview      {};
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
		/// InstallUpdate:
		/// 	Downloads the update and swaps the dll, active on the next start. Returns true on success.
		///----------------------------------------------------------------------------------------------------
		bool InstallUpdate(const Core::Version_t& aCurrent, const Core::Version_t& aRemote);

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
		/// 	Returns true if the update downloaded successfully.
		///----------------------------------------------------------------------------------------------------
		bool DownloadUpdate();

		///----------------------------------------------------------------------------------------------------
		/// Run:
		/// 	Checks if an update is available and installs it, if this client holds the patch mutex.
		///----------------------------------------------------------------------------------------------------
		void Run();
	};
}
