///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinFile.cpp
/// Description  :  Windows implementation of Core/Platform/Common/File.h.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Core/Platform/Common/File.h"

#include <windows.h>

namespace Raidcore::Core
{
	CAtomicFile::CAtomicFile(const std::filesystem::path& aPath)
	{
		this->Target    = aPath;
		this->Temporary = aPath;
		this->Temporary += ".tmp";

		HANDLE handle = CreateFileW(this->Temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

		if (handle != INVALID_HANDLE_VALUE)
		{
			this->Handle = handle;
		}
	}

	CAtomicFile::~CAtomicFile()
	{
		this->Discard();
	}

	bool CAtomicFile::IsOpen() const
	{
		return this->Handle != nullptr;
	}

	bool CAtomicFile::Write(const void* aData, size_t aSize)
	{
		if (!this->Handle || this->Failed) { return false; }

		const uint8_t* data = static_cast<const uint8_t*>(aData);

		while (aSize > 0)
		{
			DWORD chunk   = aSize > MAXDWORD ? MAXDWORD : static_cast<DWORD>(aSize);
			DWORD written = 0;

			if (!WriteFile(this->Handle, data, chunk, &written, nullptr) || written != chunk)
			{
				this->Failed = true;
				return false;
			}

			data  += written;
			aSize -= written;
		}

		return true;
	}

	bool CAtomicFile::Commit()
	{
		if (!this->Handle || this->Failed)
		{
			this->Discard();
			return false;
		}

		/* The data has to be on disk before the rename, otherwise a power loss can leave an empty target. */
		bool flushed = FlushFileBuffers(this->Handle);
		CloseHandle(this->Handle);
		this->Handle = nullptr;

		if (!flushed || !MoveFileExW(this->Temporary.c_str(), this->Target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		{
			DeleteFileW(this->Temporary.c_str());
			return false;
		}

		return true;
	}

	void CAtomicFile::Discard()
	{
		if (!this->Handle) { return; }

		CloseHandle(this->Handle);
		this->Handle = nullptr;

		DeleteFileW(this->Temporary.c_str());
	}

	bool WriteFileAtomic(const std::filesystem::path& aPath, std::span<const uint8_t> aData)
	{
		CAtomicFile file(aPath);

		return file.Write(aData.data(), aData.size()) && file.Commit();
	}

	bool WriteFileAtomic(const std::filesystem::path& aPath, std::string_view aText)
	{
		CAtomicFile file(aPath);

		return file.Write(aText.data(), aText.size()) && file.Commit();
	}

	bool CanRead(const std::filesystem::path& aPath)
	{
		/* Sharing only reads fails while anyone still has the file open for writing. */
		HANDLE file = CreateFileW(aPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

		if (file == INVALID_HANDLE_VALUE)
		{
			return false;
		}

		CloseHandle(file);
		return true;
	}

	/* A FILETIME counts 100ns steps since 1601. */
	static constexpr long long FILETIME_PER_SECOND = 10000000LL;
	static constexpr long long FILETIME_UNIX_EPOCH = 11644473600LL;

	long long GetLastWriteTime(const std::filesystem::path& aPath)
	{
		WIN32_FILE_ATTRIBUTE_DATA data{};

		if (!GetFileAttributesExW(aPath.c_str(), GetFileExInfoStandard, &data)) { return 0; }

		ULARGE_INTEGER time{};
		time.LowPart  = data.ftLastWriteTime.dwLowDateTime;
		time.HighPart = data.ftLastWriteTime.dwHighDateTime;

		return static_cast<long long>(time.QuadPart) / FILETIME_PER_SECOND - FILETIME_UNIX_EPOCH;
	}

	bool SetLastWriteTime(const std::filesystem::path& aPath, long long aTimestamp)
	{
		HANDLE file = CreateFileW(aPath.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

		if (file == INVALID_HANDLE_VALUE) { return false; }

		ULARGE_INTEGER time{};
		time.QuadPart = static_cast<ULONGLONG>((aTimestamp + FILETIME_UNIX_EPOCH) * FILETIME_PER_SECOND);

		FILETIME writeTime{ time.LowPart, time.HighPart };
		BOOL     isSet = SetFileTime(file, nullptr, nullptr, &writeTime);

		CloseHandle(file);
		return isSet;
	}
}
