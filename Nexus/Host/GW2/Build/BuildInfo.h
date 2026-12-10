///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BuildInfo.h
/// Description  :  Retrieves the game build.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <mutex>

#include "Engine/Networking/HttpClientPool.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// CBuildInfo Class
	///----------------------------------------------------------------------------------------------------
	class CBuildInfo
	{
		public:
		CBuildInfo(Engine::CHttpClientPool* aHttpClients);

		///----------------------------------------------------------------------------------------------------
		/// GetGameBuild:
		/// 	Returns the current game build, fetched on the first call. 0 if it could not be fetched.
		///----------------------------------------------------------------------------------------------------
		uint32_t GetGameBuild();

		private:
		Engine::CHttpClientPool* HttpClients = nullptr;

		std::mutex               Mutex;
		uint32_t                 GameBuild   = 0;
	};
}
