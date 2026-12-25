///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcEnum.h
/// Description  :  Enumerations for ArcDPS API.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Raidcore::GW2::ArcDPS
{
	/* ArcDPS' addon signature, also the parent of its extensions in the addon library. */
	constexpr uint32_t SIGNATURE = 0xFFF694D1;

	///----------------------------------------------------------------------------------------------------
	/// EAddExtResult Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddExtResult : int32_t
	{
		NotInitialized = -1,
		Success = 0,
		ExtensionError,
		ImGuiVersionMismatch, /* Stays loaded, without its ImGui callbacks. */
		Obsolete,
		Duplicate,
		MissingExports,
		MissingInit,
		LoadLibraryFailed,
		NoSlotsLeft,
		MissingRelease,
		Shutdown,
		RemovedViaExport
	};
}
