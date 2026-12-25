///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  File.h
/// Description  :  Atomic file writes through a temporary file that replaces the target on commit, and read checks.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>

namespace Raidcore::Core
{
	///----------------------------------------------------------------------------------------------------
	/// CAtomicFile Class
	/// 	Writes to "<target>.tmp". Commit flushes it to disk and replaces the target.
	/// 	Without a successful Commit the target stays untouched and the temporary file is deleted.
	///----------------------------------------------------------------------------------------------------
	class CAtomicFile
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Creates or truncates the temporary file next to the target.
		///----------------------------------------------------------------------------------------------------
		explicit CAtomicFile(const std::filesystem::path& aPath);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		/// 	Discards the temporary file, unless it was committed.
		///----------------------------------------------------------------------------------------------------
		~CAtomicFile();

		CAtomicFile(const CAtomicFile&) = delete;
		CAtomicFile& operator=(const CAtomicFile&) = delete;

		///----------------------------------------------------------------------------------------------------
		/// IsOpen:
		/// 	Returns true if the temporary file is open for writing.
		///----------------------------------------------------------------------------------------------------
		bool IsOpen() const;

		///----------------------------------------------------------------------------------------------------
		/// Write:
		/// 	Appends to the temporary file. Returns false if the file is not open or the write failed.
		///----------------------------------------------------------------------------------------------------
		bool Write(const void* aData, size_t aSize);

		///----------------------------------------------------------------------------------------------------
		/// Commit:
		/// 	Flushes and closes the temporary file, then replaces the target with it. Returns true on success.
		/// 	Fails if any previous write failed.
		///----------------------------------------------------------------------------------------------------
		bool Commit();

		private:
		std::filesystem::path Target;
		std::filesystem::path Temporary;
		void*                 Handle = nullptr;
		bool                  Failed = false;

		///----------------------------------------------------------------------------------------------------
		/// Discard:
		/// 	Closes and deletes the temporary file.
		///----------------------------------------------------------------------------------------------------
		void Discard();
	};

	///----------------------------------------------------------------------------------------------------
	/// WriteFileAtomic:
	/// 	Replaces the file with the given bytes. The target is either fully replaced or untouched.
	///----------------------------------------------------------------------------------------------------
	bool WriteFileAtomic(const std::filesystem::path& aPath, std::span<const uint8_t> aData);

	///----------------------------------------------------------------------------------------------------
	/// WriteFileAtomic:
	/// 	Replaces the file with the given text, written byte for byte. The target is either fully replaced or untouched.
	///----------------------------------------------------------------------------------------------------
	bool WriteFileAtomic(const std::filesystem::path& aPath, std::string_view aText);

	///----------------------------------------------------------------------------------------------------
	/// CanRead:
	/// 	Returns true if the file can be opened for reading while no one has it open for writing.
	/// 	False while a download, copy or linker still writes it, or while it is locked (e.g. an antivirus scan).
	///----------------------------------------------------------------------------------------------------
	bool CanRead(const std::filesystem::path& aPath);

	///----------------------------------------------------------------------------------------------------
	/// GetLastWriteTime:
	/// 	Returns the unix timestamp of the last write to the file, 0 on failure.
	///----------------------------------------------------------------------------------------------------
	long long GetLastWriteTime(const std::filesystem::path& aPath);

	///----------------------------------------------------------------------------------------------------
	/// SetLastWriteTime:
	/// 	Sets the last write time of the file to the unix timestamp. Works on a DLL that is loaded.
	///----------------------------------------------------------------------------------------------------
	bool SetLastWriteTime(const std::filesystem::path& aPath, long long aTimestamp);
}
