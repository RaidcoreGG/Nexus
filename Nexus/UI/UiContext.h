///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiContext.h
/// Description  :  Contains the core functionality of the User Interface.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <d3d11.h>
#include <filesystem>
#include <map>
#include <memory>
#include <utility>
#include <vector>
#include <Windows.h>

#include "Core/Logging/LogChannel.h"
#include "Core/Versioning/Version.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Engine/Graphics/Renderer/RdrWindowNotify.h"
#include "Engine/Runtime/Paths.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Engine/Inputs/RawInput/RiMessage.h"
#include "Engine/Inputs/RawInput/WndProcNotify.h"
#include "Engine/Loader/LdrNotify.h"
#include "UI/Backend/Backend.h"
#include "UI/Backend/Input.h"
#include "UI/Components/Modals/LicenseAgreementModal.h"
#include "UI/Services/Binds/BindsMgr.h"
#include "UI/Services/Components/ComponentMgr.h"
#include "UI/Services/EscapeClosing/EscapeClosing.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Fonts/FontNotify.h"
#include "UI/Services/Fonts/FontSet.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Modals/ModalMgr.h"
#include "UI/Services/Render/RenderMgr.h"
#include "UI/Services/Scaling/Scaling.h"
#include "UI/Services/Style/StyleMgr.h"

namespace Raidcore::UI
{
	constexpr const char* KB_TOGGLEHIDEUI    = "KB_TOGGLEHIDEUI";

	/* FONT_DEFAULT_BIG is the default font at this multiple of its size, the same ratio as the Menomonia fonts. */
	constexpr float       FONT_BIG_SCALE     = 4.0f / 3.0f;

	///----------------------------------------------------------------------------------------------------
	/// CUiContext Class
	///----------------------------------------------------------------------------------------------------
	class CUiContext
		: public Core::ILogChannel
		, public Engine::Input::IWndProcNotifyHandler
		, public Engine::Graphics::IRenderNotifyHandler
		, public Engine::ILoaderNotifyHandler
		, public Engine::Graphics::IWindowNotifyHandler
		, public UI::IFontUpdateNotifyHandler
		, public UI::ILanguageUpdateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnInputBindPressed:
		/// 	Receives input bind invocations.
		///----------------------------------------------------------------------------------------------------
		static void OnInputBindPressed(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUiContext(
			const Engine::CPaths*              aPaths,
			Engine::Graphics::RenderContext_t* aRenderContext,
			Engine::Input::CInputBindApi*      aInputBindApi,
			Engine::CLoader*                   aLoader
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CUiContext();

		///----------------------------------------------------------------------------------------------------
		/// OnWndProcNotify:
		/// 	Returns 0 if message was processed.
		///----------------------------------------------------------------------------------------------------
		UINT OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam) override;

		///----------------------------------------------------------------------------------------------------
		/// OnPresentNotify:
		/// 	Renders the UI.
		///----------------------------------------------------------------------------------------------------
		void OnPresentNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnSwapChainNotify:
		/// 	Releases the render target of the previous swap chain.
		///----------------------------------------------------------------------------------------------------
		void OnSwapChainNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnResizeNotify:
		/// 	Releases the render target before the buffers are resized.
		///----------------------------------------------------------------------------------------------------
		void OnResizeNotify(uint32_t aWidth, uint32_t aHeight) override;

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Sets up the backend, the first time the window and the device are known.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonDestroying:
		/// 	Waits for the frame in progress, so an addon pointer taken during it is not used after the delete.
		///----------------------------------------------------------------------------------------------------
		void OnAddonDestroying(Engine::IAddon* aAddon) override;

		///----------------------------------------------------------------------------------------------------
		/// IsBackendInitialized:
		/// 	Returns whether the backend is set up, so the UI renders and receives input.
		///----------------------------------------------------------------------------------------------------
		bool IsBackendInitialized() const;

		///----------------------------------------------------------------------------------------------------
		/// OnFontUpdateNotify:
		/// 	Applies the default font to ImGui.
		///----------------------------------------------------------------------------------------------------
		void OnFontUpdateNotify(const char* aIdentifier, ImFont* aFont) override;

		///----------------------------------------------------------------------------------------------------
		/// OnFontAtlasUpdateNotify:
		/// 	Uploads the new atlases, and io.Fonts again if it was replaced.
		///----------------------------------------------------------------------------------------------------
		void OnFontAtlasUpdateNotify(UI::EFontsUpdate aUpdate) override;

		///----------------------------------------------------------------------------------------------------
		/// OnLanguageUpdateNotify:
		/// 	Gives the font manager the active texts, so their glyphs are built.
		///----------------------------------------------------------------------------------------------------
		void OnLanguageUpdateNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// AddFontSet:
		/// 	Creates a font set, loads it and keeps it until the context is destroyed. LoadFonts loads it
		/// 	again after the default fonts. Only before the first frame.
		///----------------------------------------------------------------------------------------------------
		template<typename T, typename... Args>
		T* AddFontSet(Args&&... aArgs)
		{
			std::unique_ptr<T> fontSet = std::make_unique<T>(std::forward<Args>(aArgs)...);
			T* result = fontSet.get();

			result->Load(this->GetUserFont());

			this->FontSets.push_back(std::move(fontSet));
			return result;
		}

		///----------------------------------------------------------------------------------------------------
		/// IsLicenseAccepted:
		/// 	Returns true if the license agreement was accepted. Until then only the modals are drawn.
		///----------------------------------------------------------------------------------------------------
		bool IsLicenseAccepted();

		///----------------------------------------------------------------------------------------------------
		/// GetLocalization:
		/// 	Returns the localization component.
		///----------------------------------------------------------------------------------------------------
		UI::CLocalization* GetLocalization();

		///----------------------------------------------------------------------------------------------------
		/// GetFontManager:
		/// 	Returns the font manager.
		///----------------------------------------------------------------------------------------------------
		UI::CFontManager* GetFontManager();

		///----------------------------------------------------------------------------------------------------
		/// GetEscapeClosingService:
		/// 	Returns the escape-closing service.
		///----------------------------------------------------------------------------------------------------
		UI::CEscapeClosing* GetEscapeClosingService();

		///----------------------------------------------------------------------------------------------------
		/// GetScaling:
		/// 	Returns the scaling service.
		///----------------------------------------------------------------------------------------------------
		UI::CScaling* GetScaling();

		///----------------------------------------------------------------------------------------------------
		/// GetInput:
		/// 	Returns the UI input service.
		///----------------------------------------------------------------------------------------------------
		CUiInput* GetInput();

		///----------------------------------------------------------------------------------------------------
		/// GetBackdrop:
		/// 	Returns the blurred game frame for translucent windows.
		///----------------------------------------------------------------------------------------------------
		UI::CBackdrop* GetBackdrop();

		///----------------------------------------------------------------------------------------------------
		/// GetModals:
		/// 	Returns the modals.
		///----------------------------------------------------------------------------------------------------
		UI::CModalMgr* GetModals();

		///----------------------------------------------------------------------------------------------------
		/// GetComponents:
		/// 	Returns the components.
		///----------------------------------------------------------------------------------------------------
		UI::CComponentMgr* GetComponents();

		///----------------------------------------------------------------------------------------------------
		/// GetRenderMgr:
		/// 	Returns the render callbacks of addons.
		///----------------------------------------------------------------------------------------------------
		UI::CRenderMgr* GetRenderMgr();

		///----------------------------------------------------------------------------------------------------
		/// GetBinds:
		/// 	Returns the input and game binds prepared for display.
		///----------------------------------------------------------------------------------------------------
		UI::CBindsMgr* GetBinds();

		///----------------------------------------------------------------------------------------------------
		/// GetStyle:
		/// 	Returns the ImGui style and the Nexus colors.
		///----------------------------------------------------------------------------------------------------
		UI::CStyleMgr* GetStyle();

		///----------------------------------------------------------------------------------------------------
		/// GetFontsDirectory:
		/// 	Returns the directory of the user's font files.
		///----------------------------------------------------------------------------------------------------
		const std::filesystem::path& GetFontsDirectory() const;

		///----------------------------------------------------------------------------------------------------
		/// LoadFonts:
		/// 	Loads the default fonts, then every font set.
		///----------------------------------------------------------------------------------------------------
		void LoadFonts();

		private:
		std::filesystem::path              GlyphCache;
		std::filesystem::path              FontsDirectory;
		Engine::Graphics::RenderContext_t* RenderContext  = nullptr;
		Engine::Input::CInputBindApi*      InputBindApi   = nullptr;

		/* Destroyed in reverse order: everything below uses the ImGui context, the HUD and windows use the services. */
		std::unique_ptr<ImGuiContext, decltype(&ImGui::DestroyContext)> ImGuiCtx{ ImGui::CreateContext(), &ImGui::DestroyContext };

		UI::CLocalization  Language;
		UI::CFontManager   FontManager;
		UI::CEscapeClosing EscapeClose;
		UI::CScaling       Scaling;
		UI::CUiInput       Input;
		UI::CUiBackend     Backend;
		UI::CRenderMgr     RenderMgr;
		UI::CBindsMgr      Binds;
		UI::CStyleMgr      Style;
		UI::CModalMgr      Modals;

		std::vector<std::unique_ptr<UI::IFontSet>>   FontSets{};

		/* Drawn in this order, modals last. */
		UI::CComponentMgr  Components;

		UI::CLicenseAgreementModal* License   = nullptr;
		bool                        IsVisible = true;

		///----------------------------------------------------------------------------------------------------
		/// GetUserFont:
		/// 	Returns the path of the user's font file, empty if none is set or it does not exist.
		///----------------------------------------------------------------------------------------------------
		std::filesystem::path GetUserFont() const;
	};
}
