///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MainWindow.h
/// Description  :  Contains the logic for the main Nexus UI window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <mutex>
#include <vector>

#include "Services/Preferences/PrefSetting.h"
#include "Host/GW2/Addons/AddNotify.h"
#include "UI/Controls/CtlSubWindow.h"
#include "UI/Controls/CtlWindow.h"
#include "Engine/Graphics/Textures/TxTexture.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CMainWindow Class
	///----------------------------------------------------------------------------------------------------
	class CMainWindow : public virtual UI::IWindow, public GW2::IAddonStateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnInputBind:
		/// 	Invokes an input bind.
		///----------------------------------------------------------------------------------------------------
		static void OnInputBind(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// OnAddonStateNotify:
		/// 	Brings up the addons window when a volatile addon was disabled.
		///----------------------------------------------------------------------------------------------------
		void OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature) override;

		CMainWindow();

		~CMainWindow();

		void AddWindow(UI::ISubWindow* aWindow);
		void RemoveWindow(UI::ISubWindow* aWindow);

		void Render() override;

		void Invalidate() override;

		void Activate(const std::string& aWindowName = "");

		private:
		std::mutex               Mutex          {};
		std::vector<UI::ISubWindow*> Windows        {};
		UI::ISubWindow*              ActiveContent  {};
		bool                     IsHandleHeld   {};

		private:
		Engine::Graphics::Texture_t*               Tex_RaidcoreLogo{};

		///----------------------------------------------------------------------------------------------------
		/// RenderBackdrop:
		/// 	Draws the blurred game behind the window and the window background over it.
		///----------------------------------------------------------------------------------------------------
		void RenderBackdrop(ID3D11ShaderResourceView* aBackdrop);

		///----------------------------------------------------------------------------------------------------
		/// RenderSidebar:
		/// 	Renders the page navigation on the left.
		///----------------------------------------------------------------------------------------------------
		void RenderSidebar(float aWidth, float aHeight);

		///----------------------------------------------------------------------------------------------------
		/// RenderHeader:
		/// 	Renders the tag, title, version and close button. Holding it moves the window.
		///----------------------------------------------------------------------------------------------------
		void RenderHeader(float aWidth, float aHeight, float aTagWidth, float aTagHeight);

		///----------------------------------------------------------------------------------------------------
		/// RenderFooter:
		/// 	Renders the copyright line.
		///----------------------------------------------------------------------------------------------------
		void RenderFooter(float aWidth, float aHeight);

		///----------------------------------------------------------------------------------------------------
		/// RenderSystemMessages:
		/// 	Renders the system message banners stacked at the cursor. Returns their total height, else 0.
		///----------------------------------------------------------------------------------------------------
		float RenderSystemMessages(float aWidth);

		/* Single dismissed id of older versions, moved into DismissedMessages. */
		Services::CSetting<std::string>              DismissedMessage { "MainWindowDismissedMessage", "" };
		Services::CSetting<std::vector<std::string>> DismissedMessages{ "MainWindowDismissedMessages", {} };

		public:
		Services::CSetting<bool>           ShowAddonsAfterGameUpdate{ "ShowAddonsWindowAfterDisableUntilUpdate", false };
		Services::CSetting<bool>           BackgroundBlur{ "MainWindowBackgroundBlur", true };
	};
}
