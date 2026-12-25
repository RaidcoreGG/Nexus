///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LdrAddonBase.h
/// Description  :  Contains the interface definition for addons.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <windows.h>

#include "LdrChecksum.h"
#include "LdrEnum.h"

namespace Raidcore::Engine
{
	class IAddon;
	class CLoader;

	typedef std::function<IAddon*(std::filesystem::path aLocation)> IADDON_FACTORY;

	///----------------------------------------------------------------------------------------------------
	/// IAddon Interface Class
	///----------------------------------------------------------------------------------------------------
	class IAddon
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		virtual ~IAddon() = default;

		///----------------------------------------------------------------------------------------------------
		/// GetBase:
		/// 	Returns the base class of the addon.
		///----------------------------------------------------------------------------------------------------
		virtual IAddon* GetBase();

		///----------------------------------------------------------------------------------------------------
		/// GetSignature:
		/// 	Returns the unique signature of the addon.
		///----------------------------------------------------------------------------------------------------
		virtual uint32_t GetSignature() = 0;

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the display name of the addon.
		///----------------------------------------------------------------------------------------------------
		virtual std::string GetName() = 0;

		///----------------------------------------------------------------------------------------------------
		/// GetLocation:
		/// 	Returns the location of the addon.
		///----------------------------------------------------------------------------------------------------
		std::filesystem::path GetLocation() const;

		///----------------------------------------------------------------------------------------------------
		/// GetMD5:
		/// 	Returns the MD5 of the addon.
		///----------------------------------------------------------------------------------------------------
		MD5_t GetMD5() const;

		///----------------------------------------------------------------------------------------------------
		/// GetModule:
		/// 	Returns the module of the addon, or nullptr if it is not loaded.
		///----------------------------------------------------------------------------------------------------
		HMODULE GetModule() const;

		///----------------------------------------------------------------------------------------------------
		/// IsLoaded:
		/// 	Returns true, if the addon is loaded.
		///----------------------------------------------------------------------------------------------------
		bool IsLoaded() const;

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Loads the addon.
		///----------------------------------------------------------------------------------------------------
		virtual void Load() = 0;

		///----------------------------------------------------------------------------------------------------
		/// Unload:
		/// 	Unloads the addon.
		///----------------------------------------------------------------------------------------------------
		virtual void Unload() = 0;

		///----------------------------------------------------------------------------------------------------
		/// Uninstall:
		/// 	Uninstalls the addon.
		///----------------------------------------------------------------------------------------------------
		virtual void Uninstall() = 0;

		///----------------------------------------------------------------------------------------------------
		/// Inspect:
		/// 	Re-reads the file after it changed on disk. Reloads a loaded addon, loads an unloaded one if
		/// 	wanted. The factory queues the first inspect and load itself.
		///----------------------------------------------------------------------------------------------------
		virtual void Inspect() = 0;

		///----------------------------------------------------------------------------------------------------
		/// Destroy:
		/// 	Queues unloading the addon for good; no other action runs afterwards. The loader queues it
		/// 	before every delete, and the destructor waits for it.
		///----------------------------------------------------------------------------------------------------
		virtual void Destroy() = 0;

		///----------------------------------------------------------------------------------------------------
		/// WaitDestroyed:
		/// 	Waits until the queued Destroy finished, at most until aDeadline. Returns false if it is still
		/// 	running then: the destructor would wait for it.
		///----------------------------------------------------------------------------------------------------
		virtual bool WaitDestroyed(std::chrono::steady_clock::time_point aDeadline) = 0;

		///----------------------------------------------------------------------------------------------------
		/// OwnsAddress:
		/// 	Returns true, if the passed aAddress belongs to this addon.
		///----------------------------------------------------------------------------------------------------
		bool OwnsAddress(void* aAddress) const;

		protected:
		EAddonState           State       = EAddonState::None;
		std::filesystem::path Location;
		MD5_t                 MD5         = {};
		HMODULE               Module      = nullptr;
		size_t                ModuleSize  = 0;

		///----------------------------------------------------------------------------------------------------
		/// SetLocation:
		/// 	Sets a new location for the addon.
		///----------------------------------------------------------------------------------------------------
		void SetLocation(std::filesystem::path aLocation);

		friend class CLoader;
	};
}
