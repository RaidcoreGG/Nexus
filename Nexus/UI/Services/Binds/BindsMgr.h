///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindsMgr.h
/// Description  :  Contains the implementation to display InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/Inputs/InputBinds/IbBind.h"
#include "Engine/Inputs/InputBinds/IbMapping.h"
#include "Engine/Inputs/InputBinds/IbNotify.h"

namespace Raidcore::Engine
{
	class CLoader;
}

namespace Raidcore::Engine::Input
{
	class CInputBindApi;
}

namespace Raidcore::UI
{
	struct InputBindPacked_t
	{
		std::string        KeysText{};
		Engine::Input::IbMapping_t Bind    {};
	};

	struct InputBindCategory_t
	{
		std::string                                        Name      {};
		std::unordered_map<std::string, InputBindPacked_t> InputBinds{};
	};

	enum class EBindEditType
	{
		None,
		Nexus,
		Custom
	};

	///----------------------------------------------------------------------------------------------------
	/// CBindsMgr Class
	///----------------------------------------------------------------------------------------------------
	class CBindsMgr : public Engine::Input::IInputBindUpdateNotifyHandler
	{
		public:
		CBindsMgr(Engine::Input::CInputBindApi* aInputBindApi, Engine::CLoader* aLoader);

		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		virtual ~CBindsMgr();

		///----------------------------------------------------------------------------------------------------
		/// GetInputBinds:
		/// 	Returns a copy of the display input binds.
		///----------------------------------------------------------------------------------------------------
		std::vector<InputBindCategory_t> GetInputBinds();

		///----------------------------------------------------------------------------------------------------
		/// GetInputBinds:
		/// 	Returns a copy of the display input binds.
		///----------------------------------------------------------------------------------------------------
		std::unordered_map<std::string, InputBindPacked_t> GetInputBinds(const std::string& aCategory);

		///----------------------------------------------------------------------------------------------------
		/// OnInputBindUpdateNotify:
		/// 	Rebuilds the display binds on the next read.
		///----------------------------------------------------------------------------------------------------
		void OnInputBindUpdateNotify() override;

		private:
		Engine::Input::CInputBindApi*        InputBindApi = nullptr;
		Engine::CLoader*                     Loader       = nullptr;

		mutable std::mutex                   DisplayBindsMutex{};
		std::vector<InputBindCategory_t>     DisplayInputBinds{};
		std::atomic<bool>                    IsStale{ true };

		///----------------------------------------------------------------------------------------------------
		/// Refresh:
		/// 	Rebuilds the display binds if they are stale. Called with DisplayBindsMutex held.
		///----------------------------------------------------------------------------------------------------
		void Refresh();

		void UpdateDisplayInputBinds();
	};
}
