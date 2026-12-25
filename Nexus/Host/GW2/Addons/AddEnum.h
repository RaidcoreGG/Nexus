///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddEnum.h
/// Description  :  Enumerations for addons.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <windows.h>

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// EUpdateProvider Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EUpdateProvider : uint32_t
	{
		None,     /* Does not support auto updating */
		Raidcore, /* Provider is Raidcore (via API) */
		GitHub,   /* Provider is GitHub Releases */
		Direct,   /* Provider is direct file link */
		Self      /* Provider is self check, addon has to request manually and version will not be verified */
	};

	///----------------------------------------------------------------------------------------------------
	/// EAddonInterfaces Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddonInterfaces : uint32_t
	{
		None       = 0,
		Nexus      = 1 << 0,
		ArcDPS     = 1 << 1,
		UOAOM      = 1 << 2,
		D3D11Proxy = 1 << 3,
		DXGIProxy  = 1 << 4
	};
	DEFINE_ENUM_FLAG_OPERATORS(EAddonInterfaces)

	///----------------------------------------------------------------------------------------------------
	/// EAddonAction Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddonAction : uint32_t
	{
		None,
		Create,
		Destroy,
		Inspect,
		Load,
		Unload,
		Uninstall,
		CheckUpdate,
		CheckUpdateScheduled,
		CheckAndUpdate,
		Update,
		UpdateRequested,
		ArcUnloaded /* ArcDPS was unloaded, an extension waits for it to load again. */
	};

	///----------------------------------------------------------------------------------------------------
	/// ELoadError Enumeration
	/// 	Why the addon is in the LoadError state.
	///----------------------------------------------------------------------------------------------------
	enum class ELoadError : uint32_t
	{
		None,
		LibraryFailed,       /* LoadLibrary failed for a reason that a retry does not fix. */
		NoInterface,         /* The file is not an addon of any supported type. */
		MissingRequirements, /* The addon definition is missing or does not fulfill the minimum requirements. */
		WrongAPI,            /* The addon requested an API revision that does not exist. */
		Duplicate            /* Another installed file has the same signature. */
	};

	///----------------------------------------------------------------------------------------------------
	/// EUpdateCheckResult Enumeration
	/// 	The result of an on-demand update check.
	///----------------------------------------------------------------------------------------------------
	enum class EUpdateCheckResult : uint32_t
	{
		Failed,
		UpToDate,
		Available, /* Found, but the update mode does not apply it, or applying it failed. */
		Updated
	};

	///----------------------------------------------------------------------------------------------------
	/// EAddonFlags Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddonFlags : uint32_t
	{
		None            = 0,
		RunningAction   = 1 << 0,
		Destroying      = 1 << 1,
		FileLocked      = 1 << 2,
		StateLocked     = 1 << 3,
		Uninstalled     = 1 << 5,
		UpdateAvailable = 1 << 6
	};
	DEFINE_ENUM_FLAG_OPERATORS(EAddonFlags)
}
