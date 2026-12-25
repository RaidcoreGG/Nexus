///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CfgManager.h
/// Description  :  Manager for addon configurations.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <unordered_map>

#include "Config.h"
#include "Core/Logging/LogChannel.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// CConfigMgr Class
	///----------------------------------------------------------------------------------------------------
	class CConfigMgr : public Core::ILogChannel
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CConfigMgr(std::filesystem::path aConfigPath, std::vector<uint32_t> aWhitelist = {});

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CConfigMgr();

		///----------------------------------------------------------------------------------------------------
		/// SaveConfigs:
		/// 	Saves the addon configs to disk.
		///----------------------------------------------------------------------------------------------------
		void SaveConfigs();

		///----------------------------------------------------------------------------------------------------
		/// RegisterConfig:
		/// 	Returns the config of the given addon signature or registers them, if they don't exist.
		///----------------------------------------------------------------------------------------------------
		Config_t* RegisterConfig(uint32_t aSignature);

		///----------------------------------------------------------------------------------------------------
		/// FindByFileName:
		/// 	Returns the config an addon file used last and its signature, or nullptr. For files that do not
		/// 	tell their signature until they are loaded.
		///----------------------------------------------------------------------------------------------------
		Config_t* FindByFileName(const std::string& aFileName, uint32_t& aOutSignature);

		///----------------------------------------------------------------------------------------------------
		/// SetFileName:
		/// 	Remembers the file of an addon. Any other addon that used the file name before loses it.
		///----------------------------------------------------------------------------------------------------
		void SetFileName(uint32_t aSignature, const std::string& aFileName);

		///----------------------------------------------------------------------------------------------------
		/// DeleteConfig:
		/// 	Deletes the config of the given addon signature, also deletes it from disk.
		///----------------------------------------------------------------------------------------------------
		void DeleteConfig(uint32_t aSignature);

		///----------------------------------------------------------------------------------------------------
		/// IsReadOnly:
		/// 	Returns true, if config changes won't be saved.
		///----------------------------------------------------------------------------------------------------
		bool IsReadOnly() const;

		private:
		bool                                    ReadOnly = false;
		std::filesystem::path                   Path;

		std::mutex                              Mutex;
		std::mutex                              SaveMutex;
		std::unordered_map<uint32_t, Config_t*> Configs;
		std::vector<uint32_t>                   Whitelist;

		///----------------------------------------------------------------------------------------------------
		/// LoadConfigs:
		/// 	Loads the addon configs from disk.
		///----------------------------------------------------------------------------------------------------
		void LoadConfigs();
	};
}
