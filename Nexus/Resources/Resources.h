///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Resources.h
/// Description  :  Embedded files of Nexus, generated from Resources.inc.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Services/Resources/PackFile.h"

///----------------------------------------------------------------------------------------------------
/// Raidcore::Resources Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Resources
{
#define PACK_FILE(name, type, path) inline constexpr Raidcore::Services::CPackFile name{ #name, Raidcore::Services::EPackFileType::type };
#define PACK_FILE_COMPRESSED(name, type, path) inline constexpr Raidcore::Services::CPackFile name{ #name, Raidcore::Services::EPackFileType::type, Raidcore::Services::EPackFileCompression::Gzip };
#include "Resources.inc"
#undef PACK_FILE_COMPRESSED
#undef PACK_FILE
}
