///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CfgManager.cpp
/// Description  :  Manager for addon configurations.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CfgManager.h"

#include <fstream>

#include "Core/Platform/Common/File.h"

#pragma warning(push, 0)
#include "Services/Json/nlohmann/json.hpp"
#pragma warning(pop)
using json = nlohmann::json;

namespace Raidcore::GW2
{
	/* Config Migration Keys */
	constexpr const char* KM_PAUSEUPDATES  = "IsPausingUpdates";

	/* Config Active Keys */
	constexpr const char* K_SIGNATURE      = "Signature";
	constexpr const char* K_ISFAVORITE     = "IsFavorite";
	constexpr const char* K_UPDATEMODE     = "UpdateMode";
	constexpr const char* K_PRERELEASES    = "AllowPrereleases";
	constexpr const char* K_ISLOADED       = "IsLoaded";
	constexpr const char* K_DISABLEVERSION = "DisableVersion";
	constexpr const char* K_LASTGAMEBUILD  = "LastGameBuild";
	constexpr const char* K_NAME           = "Name";
	constexpr const char* K_FILENAME       = "FileName";

	CConfigMgr::CConfigMgr(std::filesystem::path aConfigPath, std::vector<uint32_t> aWhitelist) : Core::ILogChannel("Config")
	{
		if (aConfigPath.empty())
		{
			throw "Config path can't be empty.";
		}

		this->ReadOnly = aWhitelist.size() > 0;
		this->Path = aConfigPath;
		this->Whitelist = aWhitelist;

		this->LoadConfigs();
	}

	CConfigMgr::~CConfigMgr()
	{
	}

	void CConfigMgr::SaveConfigs()
	{
		if (this->ReadOnly) { return; }

		/* Held across snapshot and write: concurrent saves share the .tmp file and an older snapshot must not overwrite a newer one. */
		const std::lock_guard<std::mutex> saveLock(this->SaveMutex);

		json cfgPack = json::array();

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			for (auto& [sig, cfg] : this->Configs)
			{
				/* Do not save, if it was uninstalled. */
				if (!cfg->Persist) { continue; }

				/* Map values. Add signature to identify. */
				json cfgJSON = json{
					{ K_SIGNATURE,      sig                   },
					{ K_ISFAVORITE,     cfg->IsFavorite       },
					{ K_UPDATEMODE,     cfg->UpdateMode       },
					{ K_PRERELEASES,    cfg->AllowPreReleases },
					{ K_ISLOADED     ,  cfg->LastLoadState    },
					{ K_DISABLEVERSION, cfg->DisableVersion   },
					{ K_LASTGAMEBUILD,  cfg->LastGameBuild    },
					{ K_NAME,           cfg->LastName         }
				};

				if (!cfg->FileName.empty())
				{
					cfgJSON[K_FILENAME] = cfg->FileName;
				}

				cfgPack.push_back(cfgJSON);
			}
		}

		if (!Core::WriteFileAtomic(this->Path, cfgPack.dump(1, '\t') + "\n"))
		{
			this->LogWarning(
				"Failed to write \"%s\".",
				this->Path.string().c_str()
			);
		}
	}

	Config_t* CConfigMgr::RegisterConfig(uint32_t aSignature)
	{
		if (aSignature == 0) { return nullptr; }

		Config_t* config = nullptr;

		/* Scoping for mutex. */
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			auto it = this->Configs.find(aSignature);

			if (it != this->Configs.end())
			{
				return it->second;
			}

			config = new Config_t();
			this->Configs.emplace(aSignature, config);
		}

		this->SaveConfigs();

		return config;
	}

	Config_t* CConfigMgr::FindByFileName(const std::string& aFileName, uint32_t& aOutSignature)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto& [sig, cfg] : this->Configs)
		{
			if (!cfg->FileName.empty() && _stricmp(cfg->FileName.c_str(), aFileName.c_str()) == 0)
			{
				aOutSignature = sig;
				return cfg;
			}
		}

		return nullptr;
	}

	void CConfigMgr::SetFileName(uint32_t aSignature, const std::string& aFileName)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto& [sig, cfg] : this->Configs)
		{
			if (sig == aSignature)
			{
				cfg->FileName = aFileName;
			}
			else if (_stricmp(cfg->FileName.c_str(), aFileName.c_str()) == 0)
			{
				cfg->FileName.clear();
			}
		}
	}

	void CConfigMgr::DeleteConfig(uint32_t aSignature)
	{
		/* Scoping for mutex. */
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			auto it = this->Configs.find(aSignature);

			if (it == this->Configs.end())
			{
				return;
			}

			delete it->second;
			this->Configs.erase(it);
		}

		this->SaveConfigs();
	}

	bool CConfigMgr::IsReadOnly() const
	{
		return this->ReadOnly;
	}

	void CConfigMgr::LoadConfigs()
	{
		if (!std::filesystem::exists(this->Path)) { return; }
		if (this->Configs.size() > 0)             { return; }

		try
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			std::ifstream file(this->Path);

			if (!file.is_open())
			{
				this->LogWarning(
					"Failed to open \"%s\" for reading.",
					this->Path.string().c_str()
				);
				return;
			}

			json cfgPack = json::parse(file);

			if (cfgPack.is_null())
			{
				this->LogWarning(
					"Failed to parse \"%s\". Config was null.",
					this->Path.string().c_str()
				);
				return;
			}

			for (json& cfgJSON : cfgPack)
			{
				if (cfgJSON.is_null())              { continue; }
				if (cfgJSON[K_SIGNATURE].is_null()) { continue; }

				uint32_t sig = cfgJSON.value(K_SIGNATURE, 0);

				if (sig == 0) { continue; }

				Config_t* config = new Config_t();

				/* Migration. */
				if (!cfgJSON[KM_PAUSEUPDATES].is_null())
				{
					bool pauseUpdates = cfgJSON[KM_PAUSEUPDATES].get<bool>();
					config->UpdateMode = pauseUpdates ? EUpdateMode::Background : EUpdateMode::Automatic;
				}

				/* Load new key manually, to override migration if both exist. */
				if (!cfgJSON[K_UPDATEMODE].is_null())
				{
					config->UpdateMode = cfgJSON[K_UPDATEMODE].get<EUpdateMode>();
				}

				if (config->UpdateMode == EUpdateMode::None)
				{
					config->UpdateMode = EUpdateMode::Background;
				}

				/* Calling .value() is less writing, but redundant as defaults are set on the struct definition. */
				config->IsFavorite       = cfgJSON.value(K_ISFAVORITE,     false);
				config->AllowPreReleases = cfgJSON.value(K_PRERELEASES,    false);
				config->LastLoadState    = cfgJSON.value(K_ISLOADED,       false);
				config->DisableVersion   = cfgJSON.value(K_DISABLEVERSION, ""   );
				config->LastGameBuild    = cfgJSON.value(K_LASTGAMEBUILD,  0    );
				config->LastName         = cfgJSON.value(K_NAME,           ""   );
				config->FileName         = cfgJSON.value(K_FILENAME,       ""   );

				/* If -ggaddons sig list, compare against that. */
				if (this->ReadOnly)
				{
					config->LastLoadState = false;

					auto whitelisted = std::find(this->Whitelist.begin(), this->Whitelist.end(), sig);

					if (whitelisted != this->Whitelist.end())
					{
						config->LastLoadState = true;
					}
				}

				this->Configs.emplace(sig, config);
			}

			file.close();
		}
		catch (json::parse_error& ex)
		{
			this->LogWarning(
				"Failed to parse \"%s\". Error: %s",
				this->Path.filename().string().c_str(),
				ex.what()
			);
		}
	}
}
