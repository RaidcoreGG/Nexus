///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Loader.cpp
/// Description  :  Addon loader component.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Loader.h"

#include <cassert>

#include "Core/Platform/Common/Crypt.h"
#include "Core/Platform/Common/File.h"
#include "Engine/Diagnostics/Profiler.h"

namespace Raidcore::Engine
{
	static std::wstring NormalizeExtension(std::wstring aExtension)
	{
		for (wchar_t& c : aExtension)
		{
			if (c >= L'A' && c <= L'Z') { c += L'a' - L'A'; }
		}

		return aExtension;
	}

	CLoader::CLoader(std::filesystem::path aDirectory) : Core::ILogChannel("Loader")
	{
		this->Directory = aDirectory;

		if (!std::filesystem::exists(aDirectory))
		{
			std::filesystem::create_directories(aDirectory);
		}

		this->InitDirectoryUpdates();
	}

	CLoader::~CLoader()
	{
		this->Shutdown();
	}

	void CLoader::RegisterType(std::wstring aExtension, IADDON_FACTORY aFactoryFunction)
	{
		assert(aFactoryFunction);

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			std::wstring ext = NormalizeExtension(std::move(aExtension));

			assert(!this->Factories.contains(ext) && "Addon type already registered.");

			this->Factories[ext] = std::move(aFactoryFunction);
		}

		this->RequestScan();
	}

	bool CLoader::Shutdown()
	{
		this->IsRunning = false;

		{
			const std::lock_guard<std::mutex> lock(this->ScheduleMutex);

			if (this->ScanSchedule)
			{
				this->ScanSchedule->Cancel();
				this->ScanSchedule = nullptr;
			}

			if (this->RetrySchedule)
			{
				this->RetrySchedule->Cancel();
				this->RetrySchedule = nullptr;
			}
		}

		this->DeinitDirectoryUpdates();

		std::vector<IAddon*> addons;

		/* Waits for a scan in progress; queued scans return once they see IsRunning is false. */
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);
			std::swap(addons, this->Addons);
		}

		this->LogTrace("Shutdown. Clearing addons.");

		for (IAddon* addon : addons)
		{
			addon->Destroy();
		}

		const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + LOADER_SHUTDOWN_TIMEOUT;

		bool isComplete = true;

		for (IAddon* addon : addons)
		{
			if (addon->WaitDestroyed(deadline))
			{
				delete addon;
				continue;
			}

			isComplete = false;

			this->LogCritical(
				"Abandoned addon. Did not unload within %llds. (%s)",
				static_cast<long long>(LOADER_SHUTDOWN_TIMEOUT.count()),
				addon->GetLocation().filename().string().c_str()
			);
		}

		return isComplete;
	}

	void CLoader::InitDirectoryUpdates()
	{
		const std::lock_guard<std::mutex> lock(this->FSMutex);

		if (this->IsRunning.exchange(true))
		{
			/* Already initialized. */
			return;
		}

		bool isWatching = false;

		this->WatchDirectory = CreateFileW(
			this->Directory.c_str(),
			FILE_LIST_DIRECTORY,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr,
			OPEN_EXISTING,
			FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
			nullptr
		);

		if (this->WatchDirectory == INVALID_HANDLE_VALUE)
		{
			this->LogWarning("Addon directory changes are only polled. Reason: CreateFileW(...) failed with %u.", GetLastError());
		}
		else
		{
			this->WatchStopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

			if (this->WatchStopEvent == nullptr)
			{
				this->LogWarning("Addon directory changes are only polled. Reason: CreateEventW(...) failed with %u.", GetLastError());
				CloseHandle(this->WatchDirectory);
				this->WatchDirectory = INVALID_HANDLE_VALUE;
			}
			else
			{
				isWatching = true;
				this->WatchThread = std::thread(&CLoader::Watch, this);
				this->LogInfo("Automatic addon loading enabled.");
			}
		}

		this->SetScanInterval(isWatching ? LOADER_FALLBACK_INTERVAL : LOADER_POLL_INTERVAL);

		/* Initial discovery. */
		this->RequestScan();
	}

	void CLoader::NotifyChanges()
	{
		this->LogTrace("NotifyChanges()");

		this->RequestScan();
	}

	void CLoader::Track(std::filesystem::path aPath)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		/* Ignore, if not valid. */
		if (!this->IsValid(aPath))
		{
			this->LogInfo("Add(%s) failed. Not a valid path.", aPath.string().c_str());
			return;
		}

		IAddon* addon = this->CreateAddon(aPath);

		if (addon)
		{
			addon->Load();
		}
	}

	void CLoader::LoadSafe(std::filesystem::path aPath)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);
		this->Load(aPath);
	}

	void CLoader::UnloadSafe(std::filesystem::path aPath)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);
		this->Unload(aPath);
	}

	void CLoader::UninstallSafe(std::filesystem::path aPath)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);
		this->Uninstall(aPath);
	}

	IAddon* CLoader::GetOwner(void* aAddress) const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (IAddon* addon : this->Addons)
		{
			if (addon->OwnsAddress(aAddress))
			{
				return addon;
			}
		}

		return nullptr;
	}

	bool CLoader::IsTrackedSafe(uint32_t aSignature, IAddon* aAddon) const
	{
		std::lock_guard<std::mutex> lock(this->Mutex);

		return this->IsTracked(aSignature, aAddon);
	}

	const std::filesystem::path& CLoader::GetDirectory() const
	{
		return this->Directory;
	}

	bool CLoader::IsTrackedSafe(std::filesystem::path aPath, IAddon* aAddon) const
	{
		std::lock_guard<std::mutex> lock(this->Mutex);

		return this->IsTracked(aPath, aAddon);
	}

	bool CLoader::IsTrackedSafe(MD5_t aMD5, IAddon* aAddon) const
	{
		std::lock_guard<std::mutex> lock(this->Mutex);

		return this->IsTracked(aMD5, aAddon);
	}

	std::vector<IAddon*> CLoader::GetAddons() const
	{
		std::lock_guard<std::mutex> lock(this->Mutex);

		return this->Addons;
	}

	void CLoader::DeinitDirectoryUpdates()
	{
		const std::lock_guard<std::mutex> lock(this->FSMutex);

		if (this->WatchStopEvent != nullptr)
		{
			SetEvent(this->WatchStopEvent);
		}

		if (this->WatchThread.joinable())
		{
			this->WatchThread.join();
		}

		if (this->WatchStopEvent != nullptr)
		{
			CloseHandle(this->WatchStopEvent);
			this->WatchStopEvent = nullptr;
		}

		if (this->WatchDirectory != INVALID_HANDLE_VALUE)
		{
			CloseHandle(this->WatchDirectory);
			this->WatchDirectory = INVALID_HANDLE_VALUE;
		}
	}

	void CLoader::Watch()
	{
		std::vector<DWORD> buffer(LOADER_WATCH_BUFFER_SIZE / sizeof(DWORD));

		OVERLAPPED overlapped{};
		overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

		if (overlapped.hEvent == nullptr)
		{
			this->LogWarning("Addon directory changes are only polled. Reason: CreateEventW(...) failed with %u.", GetLastError());
			this->SetScanInterval(LOADER_POLL_INTERVAL);
			return;
		}

		bool isReading = false;
		bool isStopped = false;
		bool hasChanges = false;
		std::chrono::steady_clock::time_point lastChange{};

		while (true)
		{
			if (!isReading)
			{
				ResetEvent(overlapped.hEvent);

				BOOL issued = ReadDirectoryChangesW(
					this->WatchDirectory,
					buffer.data(),
					static_cast<DWORD>(buffer.size() * sizeof(DWORD)),
					FALSE,
					FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE,
					nullptr,
					&overlapped,
					nullptr
				);

				if (!issued)
				{
					this->LogWarning("Addon directory changes are only polled. Reason: ReadDirectoryChangesW(...) failed with %u.", GetLastError());
					break;
				}

				isReading = true;
			}

			DWORD timeout = INFINITE;

			if (hasChanges)
			{
				auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(LOADER_SETTLE_DELAY - (std::chrono::steady_clock::now() - lastChange));
				timeout = remaining.count() > 0 ? static_cast<DWORD>(remaining.count()) : 0;
			}

			HANDLE handles[] = { overlapped.hEvent, this->WatchStopEvent };
			DWORD wait = WaitForMultipleObjects(2, handles, FALSE, timeout);

			if (wait == WAIT_TIMEOUT)
			{
				hasChanges = false;
				this->RequestScan();
				continue;
			}

			if (wait != WAIT_OBJECT_0)
			{
				if (wait == WAIT_OBJECT_0 + 1)
				{
					isStopped = true;
				}
				else
				{
					this->LogWarning("Addon directory changes are only polled. Reason: WaitForMultipleObjects(...) returned %u.", wait);
				}

				/* The buffer must outlive the request, so wait for the cancellation to complete. */
				DWORD ignored = 0;
				CancelIoEx(this->WatchDirectory, &overlapped);
				GetOverlappedResult(this->WatchDirectory, &overlapped, &ignored, TRUE);
				break;
			}

			isReading = false;

			DWORD bytes = 0;
			bool isRelevant = false;

			if (GetOverlappedResult(this->WatchDirectory, &overlapped, &bytes, FALSE))
			{
				/* No records means the buffer overflowed and changes were dropped. */
				isRelevant = bytes == 0;

				const BYTE* record = reinterpret_cast<const BYTE*>(buffer.data());

				while (!isRelevant)
				{
					const FILE_NOTIFY_INFORMATION* info = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(record);
					std::wstring_view name(info->FileName, info->FileNameLength / sizeof(wchar_t));

					isRelevant = this->GetFactory(std::filesystem::path(name)) != nullptr;

					if (info->NextEntryOffset == 0) { break; }

					record += info->NextEntryOffset;
				}
			}
			else
			{
				DWORD error = GetLastError();

				if (error != ERROR_NOTIFY_ENUM_DIR)
				{
					this->LogWarning("Addon directory changes are only polled. Reason: GetOverlappedResult(...) failed with %u.", error);
					break;
				}

				isRelevant = true;
			}

			if (isRelevant)
			{
				hasChanges = true;
				lastChange = std::chrono::steady_clock::now();
			}
		}

		CloseHandle(overlapped.hEvent);

		if (!isStopped)
		{
			if (hasChanges)
			{
				this->RequestScan();
			}

			this->SetScanInterval(LOADER_POLL_INTERVAL);
		}
	}

	void CLoader::SetScanInterval(std::chrono::milliseconds aInterval)
	{
		const std::lock_guard<std::mutex> lock(this->ScheduleMutex);

		if (this->ScanSchedule)
		{
			this->ScanSchedule->Cancel();
			this->ScanSchedule = nullptr;
		}

		if (!this->IsRunning)
		{
			return;
		}

		this->ScanSchedule = Clockwork::Schedule(aInterval, [this](Clockwork::CancellationToken aToken)
		{
			this->RequestScan();
		}, std::chrono::steady_clock::now() + aInterval);
	}

	void CLoader::RequestScan()
	{
		if (!this->IsRunning)
		{
			return;
		}

		/* At most one scan waits while another runs; requests in between are covered by the waiting one. */
		if (this->IsScanQueued.exchange(true))
		{
			return;
		}

		Clockwork::Run<void>(Clockwork::ETaskPriority::Low, [this](Clockwork::CancellationToken aToken)
		{
			this->IsScanQueued = false;
			this->ProcessChanges();
		});
	}

	void CLoader::RequestRetryScan(std::chrono::steady_clock::time_point aDue)
	{
		const std::lock_guard<std::mutex> lock(this->ScheduleMutex);

		if (!this->IsRunning)
		{
			return;
		}

		if (this->RetrySchedule)
		{
			if (this->RetrySchedule->GetNextExecution() <= aDue)
			{
				return;
			}

			this->RetrySchedule->Cancel();
		}

		std::chrono::milliseconds delay = std::chrono::duration_cast<std::chrono::milliseconds>(aDue - std::chrono::steady_clock::now());

		this->RetrySchedule = Clockwork::Delay((std::max)(delay, std::chrono::milliseconds(0)), [this](Clockwork::CancellationToken aToken)
		{
			{
				const std::lock_guard<std::mutex> lock(this->ScheduleMutex);

				/* Replaced by an earlier retry. Checked under the lock it was cancelled under. */
				if (aToken.IsCancelled()) { return; }

				this->RetrySchedule = nullptr;
			}

			this->RequestScan();
		});
	}

	std::chrono::steady_clock::time_point CLoader::UpdateBusyFiles(const std::vector<std::filesystem::path>& aBusy)
	{
		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
		const std::chrono::milliseconds maxDelay = std::chrono::duration_cast<std::chrono::milliseconds>(LOADER_FALLBACK_INTERVAL);

		std::map<std::filesystem::path, LoaderBusyFile_t> busyFiles;
		std::chrono::steady_clock::time_point earliest = (std::chrono::steady_clock::time_point::max)();

		for (const std::filesystem::path& path : aBusy)
		{
			LoaderBusyFile_t entry{ LOADER_BUSY_RETRY_DELAY, now + LOADER_BUSY_RETRY_DELAY };

			auto it = this->BusyFiles.find(path);

			if (it != this->BusyFiles.end())
			{
				entry = it->second;

				/* Scans before the due time, e.g. from the watcher, do not count as a retry. */
				if (now >= entry.Due)
				{
					entry.Delay = (std::min)(entry.Delay * 2, maxDelay);
					entry.Due = now + entry.Delay;
				}
			}

			earliest = (std::min)(earliest, entry.Due);
			busyFiles[path] = entry;
		}

		this->BusyFiles = std::move(busyFiles);

		return earliest;
	}

	bool CLoader::IsValid(const std::filesystem::path& aPath)
	{
		if (aPath.empty()) { return false; }

		if (std::filesystem::is_symlink(aPath))
		{
			/* Resolve symlinks recursively. A valid file has to be at the end of it. */
			return this->IsValid(std::filesystem::read_symlink(aPath));
		}

		if (!std::filesystem::exists(aPath)) { return false; }

		if (std::filesystem::is_directory(aPath)) { return false; }

		if (std::filesystem::file_size(aPath) == 0) { return false; }

		if (!this->GetFactory(aPath)) { return false; }

		return true;
	}

	const IADDON_FACTORY* CLoader::GetFactory(const std::filesystem::path& aPath) const
	{
		auto it = this->Factories.find(NormalizeExtension(aPath.extension().native()));

		return it != this->Factories.end() ? &it->second : nullptr;
	}

	IAddon* CLoader::CreateAddon(const std::filesystem::path& aPath)
	{
		const IADDON_FACTORY* factory = this->GetFactory(aPath);

		if (!factory)
		{
			return nullptr;
		}

		IAddon* addon = (*factory)(aPath);

		if (addon)
		{
			this->Addons.push_back(addon);
		}

		return addon;
	}

	void CLoader::ProcessChanges()
	{
		PROFILE_SCOPE("Loader");

		std::unique_lock<std::mutex> lock(this->Mutex);

		if (!this->IsRunning)
		{
			return;
		}

		this->LogTrace("Processing changes.");

		std::vector<IAddon*> movedOrDeleted;
		std::vector<std::filesystem::path> busy;

		/* Recheck existing addons. */
		for (IAddon* addon : this->Addons)
		{
			/* Check if the file is still on disk. */
			if (!std::filesystem::exists(addon->GetLocation()))
			{
				movedOrDeleted.push_back(addon);
				continue;
			}

			/* Not a change while it is still being written or locked. */
			if (!Core::CanRead(addon->GetLocation()))
			{
				busy.push_back(addon->GetLocation());
				continue;
			}

			/* Get the MD5 of the current file on disk. */
			MD5_t md5 = Core::Crypt::MD5FromFile(addon->GetLocation());

			if (md5.empty())
			{
				busy.push_back(addon->GetLocation());
				continue;
			}

			/* If the MD5 has changed, reload the addon, or inspect it so the change is not detected again. */
			if (md5 != addon->GetMD5())
			{
				this->LogDebug("File changed: %s", addon->GetLocation().empty() ? "(null)" : addon->GetLocation().string().c_str());
				if (addon->IsLoaded())
				{
					addon->Unload();
					addon->Load();
				}
				else
				{
					addon->Inspect();
				}

				continue;
			}
		}

		/* Check for new addons. */
		for (const std::filesystem::directory_entry entry : std::filesystem::directory_iterator(this->Directory))
		{
			std::filesystem::path path = entry.path();

			/* Ignore, if not valid. */
			if (!this->IsValid(path))
			{
				continue;
			}

			/* Ignore, if already tracked. */
			if (this->IsTracked(path))
			{
				continue;
			}

			/* Picked up once the writer (download, copy, linker) is done. */
			if (!Core::CanRead(path))
			{
				busy.push_back(path);
				continue;
			}

			bool wasMoved = false;

			/* Get the MD5 of the file on disk, only needed to match it against a moved addon. */
			MD5_t md5 = movedOrDeleted.empty() ? MD5_t{} : Core::Crypt::MD5FromFile(path);

			for (auto it = movedOrDeleted.begin(); it != movedOrDeleted.end();)
			{
				IAddon* addon = *it;
				/* If the MD5 matches, safe to assume it's the same file but was moved. */
				if (addon->GetMD5() == md5)
				{
					/* Set the new location for the addon. */
					addon->SetLocation(path);

					/* Remove the addon from the temp/move list, it is accounted for. */
					it = movedOrDeleted.erase(it);

					/* Ensure no new addon is created. */
					wasMoved = true;
					break;
				}
				else
				{
					it++;
				}
			}

			/* If it is indeed a new file and not one that was moved, create a new addon. */
			if (!wasMoved)
			{
				IAddon* addon = this->CreateAddon(path);

				if (!addon) { continue; }

				this->LogDebug("New addon tracked. Loading: %s", addon->GetLocation().empty() ? "(null)" : addon->GetLocation().string().c_str());
				addon->Load();
			}
		}

		std::vector<IAddon*> removed;

		/* If any addons are left in here, they were in fact deleted or moved out of tracking. */
		for (IAddon* addon : movedOrDeleted)
		{
			if (addon->IsLoaded())
			{
				this->LogDebug("Addon no longer tracked. Unloading: %s", addon->GetLocation().empty() ? "(null)" : addon->GetLocation().string().c_str());
				addon->Unload();
			}
			else
			{
				this->LogDebug("Addon no longer tracked. Deleting: %s", addon->GetLocation().empty() ? "(null)" : addon->GetLocation().string().c_str());

				auto it = std::find(this->Addons.begin(), this->Addons.end(), addon);

				if (it != this->Addons.end())
				{
					this->Addons.erase(it);
				}

				removed.push_back(addon);
			}
		}

		const std::chrono::steady_clock::time_point retryDue = this->UpdateBusyFiles(busy);

		lock.unlock();

		if (retryDue != (std::chrono::steady_clock::time_point::max)())
		{
			this->RequestRetryScan(retryDue);
		}

		this->DestroyAddons(removed);
	}

	void CLoader::DestroyAddons(const std::vector<IAddon*>& aAddons)
	{
		/* Queued first, so the addons unload in parallel on their own queues; each delete then waits for its own. */
		for (IAddon* addon : aAddons)
		{
			addon->Destroy();
		}

		for (IAddon* addon : aAddons)
		{
			delete addon;
		}
	}

	bool CLoader::IsTracked(uint32_t aSignature, IAddon* aAddon) const
	{
		for (IAddon* addon : this->Addons)
		{
			if (addon == aAddon) { continue; }

			if (addon->GetSignature() == aSignature)
			{
				return true;
			}
		}

		return false;
	}

	bool CLoader::IsTracked(std::filesystem::path aPath, IAddon* aAddon) const
	{
		for (IAddon* addon : this->Addons)
		{
			if (addon == aAddon) { continue; }

			if (addon->GetLocation() == aPath)
			{
				return true;
			}
		}

		return false;
	}

	bool CLoader::IsTracked(MD5_t aMD5, IAddon* aAddon) const
	{
		if (aMD5.empty())
		{
			return false;
		}

		for (IAddon* addon : this->Addons)
		{
			if (addon == aAddon) { continue; }

			if (addon->GetMD5() == aMD5)
			{
				return true;
			}
		}

		return false;
	}

	void CLoader::Load(std::filesystem::path aPath)
	{
		for (IAddon* addon : this->Addons)
		{
			if (addon->GetLocation() == aPath)
			{
				this->LogDebug("CLoaderBase::Load(%s)", aPath.string().c_str());
				addon->Load();
				return;
			}
		}
	}

	void CLoader::Unload(std::filesystem::path aPath)
	{
		for (IAddon* addon : this->Addons)
		{
			if (addon->GetLocation() == aPath)
			{
				this->LogDebug("CLoaderBase::Unload(%s)", aPath.string().c_str());
				addon->Unload();
				return;
			}
		}
	}

	void CLoader::Uninstall(std::filesystem::path aPath)
	{
		for (IAddon* addon : this->Addons)
		{
			if (addon->GetLocation() == aPath)
			{
				this->LogDebug("CLoaderBase::Uninstall(%s)", aPath.string().c_str());
				addon->Uninstall();
				return;
			}
		}
	}
}
