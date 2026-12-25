///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BuildInfo.cpp
/// Description  :  Retrieves the game build.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "BuildInfo.h"

#include <cassert>
#include <string>

#include "Core/Logging/LogApi.h"
#include "Services/Networking/HttpClient.h"

namespace Raidcore::GW2
{
	CBuildInfo::CBuildInfo(Engine::CHttpClientPool* aHttpClients)
	{
		assert(aHttpClients);

		this->HttpClients = aHttpClients;
	}

	uint32_t CBuildInfo::GetGameBuild()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->GameBuild > 0)
		{
			return this->GameBuild;
		}

		Services::CHttpClient* client = this->HttpClients->Get("https://api.guildwars2.com", /*disablecache=*/ true);

		Services::HttpResponse_t result = client->Get("/v2/build");

		if (!result.Success())
		{
			Core::LogWarning(
				"GW2 BuildInfo",
				"Failed to fetch game build.\n\tError: %s",
				result.Error.c_str()
			);
			return this->GameBuild;
		}

		try
		{
			this->GameBuild = result.ContentJSON().at("id").get<uint32_t>();
			Core::LogDebug("GW2 BuildInfo", "%u", this->GameBuild);
		}
		catch (...)
		{
			Core::LogWarning("GW2 BuildInfo", "Unknown error processing \"%s\".", result.Content.c_str());
		}

		return this->GameBuild;
	}
}
