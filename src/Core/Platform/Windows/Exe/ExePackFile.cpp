///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExePackFile.cpp
/// Description  :  Read-only access to files embedded as PE resources.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ExePackFile.h"

#include <mutex>
#include <unordered_map>
#include <vector>

#include "Services/Compression/zlib/zlib.h"

/* Linker-provided base of the module this code is linked into, so no handle has to be stored. */
extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace Raidcore::Core::Windows
{
	///----------------------------------------------------------------------------------------------------
	/// GetResourceType:
	/// 	Maps an entry type to the resource type Nexus.rc emits for it (Pack##type, see Resources.inc).
	///----------------------------------------------------------------------------------------------------
	static LPCSTR GetResourceType(EPackFileType aType)
	{
		switch (aType)
		{
			case EPackFileType::Binary: { return "PackBinary"; }
			case EPackFileType::Text:   { return "PackText"; }
			case EPackFileType::Font:   { return "PackFont"; }
			case EPackFileType::Audio:  { return "PackAudio"; }
			case EPackFileType::Image:  { return "PackImage"; }
			case EPackFileType::Video:  { return "PackVideo"; }
		}

		return nullptr;
	}

	///----------------------------------------------------------------------------------------------------
	/// Inflate:
	/// 	Returns the decompressed contents of a gzip resource, or an empty span on failure.
	/// 	The result is cached per resource and never released, so it stays valid like the resource itself.
	///----------------------------------------------------------------------------------------------------
	static std::span<const uint8_t> Inflate(std::span<const uint8_t> aData)
	{
		static std::mutex s_Mutex;
		static std::unordered_map<const uint8_t*, std::vector<uint8_t>> s_Cache;

		std::scoped_lock lock(s_Mutex);

		auto it = s_Cache.find(aData.data());
		if (it != s_Cache.end())
		{
			return it->second;
		}

		/* Smallest gzip member: 10 byte header, empty deflate block, 8 byte trailer. */
		if (aData.size() < 20)
		{
			return {};
		}

		/* The trailer ends with the uncompressed size, little-endian. */
		const uint8_t* trailer = aData.data() + aData.size() - 4;
		uint32_t size = trailer[0] | (trailer[1] << 8) | (trailer[2] << 16) | (static_cast<uint32_t>(trailer[3]) << 24);
		if (!size)
		{
			return {};
		}

		std::vector<uint8_t> data(size);

		z_stream stream{};
		if (inflateInit2(&stream, 16 + MAX_WBITS) != Z_OK)
		{
			return {};
		}

		stream.next_in   = const_cast<Bytef*>(aData.data());
		stream.avail_in  = static_cast<uInt>(aData.size());
		stream.next_out  = data.data();
		stream.avail_out = size;

		bool success = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_out == size;
		inflateEnd(&stream);

		if (!success)
		{
			return {};
		}

		return s_Cache.emplace(aData.data(), std::move(data)).first->second;
	}

	CPackFile::CPackFile(uint32_t aID, LPCSTR aResourceType, HMODULE aModule)
	{
		this->Name         = MAKEINTRESOURCEA(aID);
		this->ResourceType = aResourceType;
		this->Module       = aModule;
	}

	std::span<const uint8_t> CPackFile::GetBytes() const
	{
		HMODULE module = this->Module ? this->Module : reinterpret_cast<HMODULE>(&__ImageBase);

		LPCSTR type = this->ResourceType ? this->ResourceType : GetResourceType(this->Type);
		if (!type)
		{
			return {};
		}

		HRSRC hRes = FindResourceA(module, this->Name, type);
		if (!hRes)
		{
			return {};
		}

		HGLOBAL hLRes = LoadResource(module, hRes);
		if (!hLRes)
		{
			return {};
		}

		LPVOID pLRes = LockResource(hLRes);
		if (!pLRes)
		{
			return {};
		}

		DWORD dwResSz = SizeofResource(module, hRes);
		if (!dwResSz)
		{
			return {};
		}

		std::span<const uint8_t> data{ static_cast<const uint8_t*>(pLRes), dwResSz };

		if (this->Compression == EPackFileCompression::Gzip)
		{
			return Inflate(data);
		}

		return data;
	}
}
