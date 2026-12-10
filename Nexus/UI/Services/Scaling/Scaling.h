///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Scaling.h
/// Description  :  Contains the implementation for UI scaling.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Services/Preferences/PrefSetting.h"
#include <windows.h>
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Engine/Graphics/Renderer/RdrWindowNotify.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "UI/Services/Scaling/ScalingNotify.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CScaling Class
	///----------------------------------------------------------------------------------------------------
	class CScaling
		: public Engine::Graphics::IRenderNotifyHandler
		, public Engine::Graphics::IWindowNotifyHandler
		, public UI::IScalingUpdateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Reads the DPI and the size of the window on the render context, again once it is known.
		///----------------------------------------------------------------------------------------------------
		CScaling(Engine::Graphics::RenderContext_t* aRenderCtx);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CScaling();

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Reads the DPI and the size of the window, before the UI backend is set up.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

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
		/// UpdateResolution:
		/// 	Updates the minimum resolution scaling.
		///----------------------------------------------------------------------------------------------------
		void UpdateResolution(UINT aWidth, UINT aHeight);

		///----------------------------------------------------------------------------------------------------
		/// GetScale:
		/// 	Returns the product of the DPI and minimum resolution scaling, as last notified.
		///----------------------------------------------------------------------------------------------------
		float GetScale() const;

		private:
		Engine::Graphics::RenderContext_t* RenderContext;

		float             DpiScalingFactor;
		float             EffectiveDpiScalingFactor;
		float             MinResolutionScalingFactor;

		///----------------------------------------------------------------------------------------------------
		/// UpdateScaling:
		/// 	Notifies the product of the DPI and minimum resolution scaling.
		///----------------------------------------------------------------------------------------------------
		void UpdateScaling();
		public:
		Services::CSetting<bool>    DpiScaling { "DPIScaling", true, [this](const bool&) { this->UpdateDPI(); } };
	};
}
