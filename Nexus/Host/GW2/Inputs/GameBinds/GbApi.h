///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GbApi.h
/// Description  :  Provides functions for game InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <mutex>
#include <unordered_map>

#include "GbEnum.h"

#include "Engine/Events/EvtApi.h"
#include "Engine/Inputs/InputBinds/IbBind.h"
#include "Engine/Inputs/InputBinds/IbNotify.h"
#include "GbNotify.h"
#include "Engine/Inputs/RawInput/RiApi.h"
#include "Core/Logging/LogChannel.h"
#include "Engine/Graphics/Renderer/RdrContext.h"

#define WM_PASSTHROUGH_FIRST WM_USER + 7997
#define WM_PASSTHROUGH_LAST  WM_USER + 7997 + WM_USER - 1

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// MultiInputBind_t Struct
	///----------------------------------------------------------------------------------------------------
	struct MultiInputBind_t
	{
		Engine::Input::Bind_t Primary;
		Engine::Input::Bind_t Secondary;
	};

	///----------------------------------------------------------------------------------------------------
	/// CGameBindsApi Class
	///----------------------------------------------------------------------------------------------------
	class CGameBindsApi
		: public Core::ILogChannel
		, public Engine::Input::IWndProcNotifyHandler
		, public IGameBindChangedNotifyHandler
		, public Engine::Input::IInputBindUpdateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CGameBindsApi(
			Engine::Input::CRawInputApi*         aRawInputApi,
			Engine::CEventApi*                   aEventApi,
			Engine::Graphics::RenderContext_t*   aRenderContext,
			std::filesystem::path aConfigPath
		);
		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CGameBindsApi();

		///----------------------------------------------------------------------------------------------------
		/// OnWndProcNotify:
		/// 	Shifts game only messages back to the normal range. Never consumes.
		///----------------------------------------------------------------------------------------------------
		UINT OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam) override;

		///----------------------------------------------------------------------------------------------------
		/// OnGameBindChangedNotify:
		/// 	Applies a game bind changed in the game as a runtime bind and refreshes the UI.
		///----------------------------------------------------------------------------------------------------
		void OnGameBindChangedNotify(EGameBinds aGameBind, const Engine::Input::Bind_t& aInputBind, bool aIsPrimary) override;

		///----------------------------------------------------------------------------------------------------
		/// SendWndProcToGame:
		/// 	Skips all WndProc callbacks and sends it directly to the original.
		///----------------------------------------------------------------------------------------------------
		LRESULT SendWndProcToGame(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

		///----------------------------------------------------------------------------------------------------
		/// PressAsync:
		/// 	Presses the keys of a game bind.
		///----------------------------------------------------------------------------------------------------
		void PressAsync(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// ReleaseAsync:
		/// 	Releases the keys of a game bind.
		///----------------------------------------------------------------------------------------------------
		void ReleaseAsync(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// InvokeAsync:
		/// 	Presses and releases the keys of a game bind.
		/// 	aDuration is the wait time in milliseconds between press and release.
		///----------------------------------------------------------------------------------------------------
		void InvokeAsync(EGameBinds aGameBind, int aDuration);

		///----------------------------------------------------------------------------------------------------
		/// Press:
		/// 	Presses the keys of a game bind.
		///----------------------------------------------------------------------------------------------------
		void Press(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// Release:
		/// 	Releases the keys of a game bind.
		///----------------------------------------------------------------------------------------------------
		void Release(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// RestoreModifiers:
		/// 	Restores the modifiers as polled from the system.
		///----------------------------------------------------------------------------------------------------
		void RestoreModifiers();

		///----------------------------------------------------------------------------------------------------
		/// IsBound:
		/// 	Returns whether a game bind has a Bind_t set or not.
		///----------------------------------------------------------------------------------------------------
		bool IsBound(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Gets a game bind.
		/// 	Returns nullptr, if it doesn't exist.
		///----------------------------------------------------------------------------------------------------
		const MultiInputBind_t* Get(EGameBinds aGameBind);

		///----------------------------------------------------------------------------------------------------
		/// Set:
		/// 	Sets a game bind.
		///----------------------------------------------------------------------------------------------------
		void Set(EGameBinds aGameBind, Engine::Input::Bind_t aInputBind, bool aIsPrimary, bool aIsRuntimeBind);

		///----------------------------------------------------------------------------------------------------
		/// GetRegistry:
		/// 	Returns a copy of the registry.
		///----------------------------------------------------------------------------------------------------
		std::unordered_map<EGameBinds, MultiInputBind_t> GetRegistry() const;

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Loads the saved game binds from disk.
		///----------------------------------------------------------------------------------------------------
		void Load(std::filesystem::path aPath);

		private:
		Engine::Input::CRawInputApi*                                    RawInputApi;
		Engine::CEventApi*                                              EventApi;
		Engine::Graphics::RenderContext_t*                              RenderContext;

		std::filesystem::path                            ConfigPath;

		mutable std::mutex                               Mutex;
		std::unordered_map<EGameBinds, MultiInputBind_t> Registry;

		///----------------------------------------------------------------------------------------------------
		/// AddDefaultBinds:
		/// 	Adds the default binds, if they don't already exist.
		///----------------------------------------------------------------------------------------------------
		void AddDefaultBinds();

		///----------------------------------------------------------------------------------------------------
		/// Save:
		/// 	Saves the game binds to disk.
		///----------------------------------------------------------------------------------------------------
		void Save();
	};
}
