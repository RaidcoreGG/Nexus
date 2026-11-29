///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Resources.h
/// Description  :  Embedded files of Nexus, generated from Resources.inc.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Core/Platform/Windows/Exe/ExePackFile.h"

///----------------------------------------------------------------------------------------------------
/// Raidcore::Resources Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Resources
{
#define PACK_FILE(name, type, path) inline constexpr Raidcore::Core::Windows::CPackFile name{ #name, Raidcore::Core::Windows::EPackFileType::type };
#define PACK_FILE_COMPRESSED(name, type, path) inline constexpr Raidcore::Core::Windows::CPackFile name{ #name, Raidcore::Core::Windows::EPackFileType::type, Raidcore::Core::Windows::EPackFileCompression::Gzip };
#include "Resources.inc"
#undef PACK_FILE_COMPRESSED
#undef PACK_FILE
}
