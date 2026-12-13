///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MainWindow.h
/// Description  :  Contains the logic for the main Nexus UI window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <array>
#include <memory>
#include <mutex>

#include "Core/Versioning/Version.h"
#include "Services/Preferences/PrefSetting.h"
#include "Host/GW2/Addons/AddNotify.h"
#include "UI/Controls/CtlPage.h"
#include "UI/Controls/CtlComponent.h"
#include "UI/Components/MainWindow/MainWindowBinds.h"
#include "Engine/Graphics/Textures/TxTexture.h"
#include "UI/Components/MainWindow/SnowflakeMgr.h"

namespace Raidcore::Engine::Graphics
{
	class CTextureLoader;
}

namespace Raidcore::Engine::Input
{
	class CInputBindApi;
}

namespace Raidcore::GW2
{
	class CConfigMgr;
	class CUpdater;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// EPage Enumeration
	/// 	The pages of the main window, in the order of the side navigation.
	///----------------------------------------------------------------------------------------------------
	enum class EPage
	{
		Addons,
		Library,
		Options,
		Binds,
		Log,
		Debug,
		About,
		COUNT
	};

	class CBackdrop;
	class CFontManager;

	///----------------------------------------------------------------------------------------------------
	/// CMainWindow Class
	///----------------------------------------------------------------------------------------------------
	class CMainWindow : public UI::IComponent, public GW2::IAddonStateNotifyHandler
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

		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	aVersion is shown in the header.
		///----------------------------------------------------------------------------------------------------
		CMainWindow(
			const Core::Version_t&            aVersion,
			Engine::Input::CInputBindApi*     aInputBindApi,
			Engine::Graphics::CTextureLoader* aTextureService,
			GW2::CUpdater*                    aSelfUpdater,
			GW2::CConfigMgr*                  aConfigMgr,
			UI::CFontManager*                 aFontManager,
			UI::CBackdrop*                    aBackdrop
		);

		~CMainWindow();

		void Render() override;

		///----------------------------------------------------------------------------------------------------
		/// SetPage:
		/// 	Sets the page shown for aType. Every page is set before the first render.
		///----------------------------------------------------------------------------------------------------
		void SetPage(EPage aType, std::unique_ptr<UI::IPage> aPage);

		///----------------------------------------------------------------------------------------------------
		/// Activate:
		/// 	Toggles the window.
		///----------------------------------------------------------------------------------------------------
		void Activate();

		///----------------------------------------------------------------------------------------------------
		/// Activate:
		/// 	Shows the page, or hides the window if the page is already shown.
		///----------------------------------------------------------------------------------------------------
		void Activate(EPage aPage);

		private:
		Core::Version_t                   Version        {};
		Engine::Input::CInputBindApi*     InputBindApi   = nullptr;
		Engine::Graphics::CTextureLoader* TextureService = nullptr;
		GW2::CUpdater*                    SelfUpdater    = nullptr;
		GW2::CConfigMgr*                  ConfigMgr      = nullptr;
		UI::CFontManager*                 FontManager    = nullptr;
		UI::CBackdrop*                    Backdrop       = nullptr;
		CSnowflakeMgr                     Snowflakes;

		std::mutex   Mutex       {};
		EPage        ActivePage  { EPage::Addons };
		bool         IsHandleHeld{};

		std::array<std::unique_ptr<UI::IPage>, static_cast<size_t>(EPage::COUNT)> Pages{};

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
		Services::CSetting<bool>           DisableFestiveFlair      { "DisableFestiveFlair", false };
		Services::CSetting<bool>           BackgroundBlur{ "MainWindowBackgroundBlur", true };
	};
}
