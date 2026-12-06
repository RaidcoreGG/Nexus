///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Scaling.h
/// Description  :  Contains the implementation for UI scaling.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Host/GW2/Addons/API/NexusLink.h"
#include "Services/Preferences/PrefSetting.h"
#include <windows.h>
#include "Engine/DataLink/DlApi.h"
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Host/GW2/Mumble/MblConst.h"
#include "Host/GW2/Mumble/MblNotify.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "Engine/Graphics/Renderer/RdrContext.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CScaling Class
	///----------------------------------------------------------------------------------------------------
	class CScaling
		: public GW2::IMumbleIdentityNotifyHandler
		, public Engine::Graphics::IRenderNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CScaling(
			Engine::Graphics::RenderContext_t* aRenderCtx,
			Engine::CDataLinkApi*              aDataLink
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CScaling();

		///----------------------------------------------------------------------------------------------------
		/// OnMumbleIdentityNotify:
		/// 	Updates the game UI scale.
		///----------------------------------------------------------------------------------------------------
		void OnMumbleIdentityNotify(const Mumble::Identity& aIdentity) override;

		///----------------------------------------------------------------------------------------------------
		/// OnResizeNotify:
		/// 	Updates the minimum resolution scaling before the game window raises EV_WINDOW_RESIZED.
		///----------------------------------------------------------------------------------------------------
		void OnResizeNotify(uint32_t aWidth, uint32_t aHeight) override;

		///----------------------------------------------------------------------------------------------------
		/// WndProc:
		/// 	Returns 0 if message was processed.
		///----------------------------------------------------------------------------------------------------
		UINT WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

		///----------------------------------------------------------------------------------------------------
		/// UpdateDPI:
		/// 	Updates the DPI factor of the UI.
		///----------------------------------------------------------------------------------------------------
		void UpdateDPI();

		///----------------------------------------------------------------------------------------------------
		/// UpdateGameUIScale:
		/// 	Updates the game dependant UI scaling.
		///----------------------------------------------------------------------------------------------------
		void UpdateGameUIScale();

		///----------------------------------------------------------------------------------------------------
		/// UpdateResolution:
		/// 	Updates the minimum resolution scaling.
		///----------------------------------------------------------------------------------------------------
		void UpdateResolution(UINT aWidth, UINT aHeight);

		private:
		Engine::Graphics::RenderContext_t* RenderContext;
		Engine::CDataLinkApi*              DataLink;
		Mumble::Identity*                  MumbleIdentity;
		GW2::NexusLinkData_t*              NexusLink;

		float             DpiScalingFactor;
		float             EffectiveDpiScalingFactor;
		float             MinResolutionScalingFactor;

		///----------------------------------------------------------------------------------------------------
		/// UpdateScaling:
		/// 	Updates the scaling factor of the UI.
		///----------------------------------------------------------------------------------------------------
		void UpdateScaling();
		public:
		Services::CSetting<bool>    DpiScaling { "DPIScaling", true, [this](const bool&) { this->UpdateDPI(); } };
		Services::CSetting<float>   LastUIScale{ "LastUIScale", GW2::SC_NORMAL };
	};
}
