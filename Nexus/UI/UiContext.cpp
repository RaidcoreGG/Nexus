///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiContext.cpp
/// Description  :  Contains the core functionality of the User Interface.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "UiContext.h"

#include <filesystem>
#include <fstream>
#include <mutex>
#include <shellscalingapi.h>
#include <string_view>
#include <vector>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/FontAwesome/IconsFontAwesome7Brands.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "Core/Basics/Base64.h"
#include "Core/Basics/Str.h"
#include "Core/Platform/Common/Time.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"
#include "UI/Services/Render/RenderGuard.h"
#include "Engine/Inputs/RawInput/RiApi.h"
#include "Engine/Inputs/RawInput/RiMessage.h"
#include "Engine/Loader/Loader.h"
#include "Resources/Resources.h"

namespace Raidcore::UI
{
	static CUiContext* s_UiContext{};

	/*static*/ void CUiContext::OnInputBindPressed(const char* aIdentifier)
	{
		if (!s_UiContext) { return; }

		std::string_view id = aIdentifier;

		if (id == KB_TOGGLEHIDEUI)
		{
			s_UiContext->IsVisible = !s_UiContext->IsVisible;
		}
	}

	CUiContext::CUiContext(
		const Engine::CPaths*              aPaths,
		Engine::Graphics::RenderContext_t* aRenderContext,
		Engine::Input::CInputBindApi*      aInputBindApi,
		Engine::CLoader*                   aLoader
	)
		: Core::ILogChannel("UI Context")
		, GlyphCache(aPaths->GetDataDirectory() / "GlyphCache.txt")
		, FontsDirectory(aPaths->GetDataDirectory() / "Fonts")
		, Language(aPaths->GetDataDirectory() / "Locales")
		, Scaling(aRenderContext)
		, Backend(aRenderContext, &this->FontManager)
		, Binds(aInputBindApi, aLoader)
		, Style(aPaths->GetDataDirectory() / "Styles")
		, Modals(aRenderContext)
		, Components(&this->EscapeClose)
	{
		this->RenderContext  = aRenderContext;
		this->InputBindApi   = aInputBindApi;

		std::filesystem::create_directories(this->FontsDirectory);

		s_UiContext = this;

		this->InputBindApi->Register(KB_TOGGLEHIDEUI, Engine::Input::EIbHandlerType::DownAsync, CUiContext::OnInputBindPressed, Engine::Input::Bind_t::FromVKey(Engine::Input::EModifiers::Ctrl, 'H'));

		this->License = this->Modals.Add<UI::CLicenseAgreementModal>();
		if (!this->License->Accepted.Get())
		{
			this->License->Open([this](UI::EModalResult)
			{
				if (!this->License->Accepted.Get())
				{
					PostMessageA(this->RenderContext->Window.Handle, WM_CLOSE, 0, 0);
				}
			});
		}

		this->Style.ApplyStyle();
		this->LoadFonts();
		this->INotifyHandler<Engine::Input::IWndProcNotifyHandler>::Attach<Engine::NotifyAfter<Engine::Input::CRawInputApi>, Engine::NotifyBefore<Engine::Input::CInputBindApi>>();
		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Attach();
		this->INotifyHandler<Engine::ILoaderNotifyHandler>::Attach();
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Attach<Engine::NotifyAfter<CScaling>>();
		this->INotifyHandler<UI::IFontUpdateNotifyHandler>::Attach();
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Attach();
	}

	CUiContext::~CUiContext()
	{
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Detach();
		this->INotifyHandler<UI::IFontUpdateNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Detach();
		this->INotifyHandler<Engine::ILoaderNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Input::IWndProcNotifyHandler>::Detach();

		this->InputBindApi->Deregister(KB_TOGGLEHIDEUI);

		s_UiContext = nullptr;
	}

	void CUiContext::OnPresentNotify()
	{
		const std::lock_guard<std::mutex> lock = this->RenderMgr.Lock();

		{
			PROFILE_SCOPE("Present/CUiContext/PreRender");

			for (GUI_RENDER callback : this->RenderMgr.GetRenderCallbacks(ERenderType::PreRender))
			{
				PROFILE_SCOPE("Render/PreRender/" + Raidcore::Engine::Diagnostics::GetModuleName(callback));
				GuardRender("PreRender callback", callback, this->GetLogChannel().c_str());
			}
		}

		if (this->Backend.AcquireRenderTarget() && this->FontManager.IsReady())
		{
			this->Input.FlushInput();

			{
				PROFILE_SCOPE("Present/CUiContext/NewFrame");
				this->Backend.NewFrame();
				ImGui::NewFrame();
			}

			if (this->License->Accepted.Get())
			{
				if (this->IsVisible)
				{
					{
						PROFILE_SCOPE("Present/CUiContext/Render");

						for (GUI_RENDER callback : this->RenderMgr.GetRenderCallbacks(ERenderType::Render))
						{
							PROFILE_SCOPE("Render/Render/" + Raidcore::Engine::Diagnostics::GetModuleName(callback));
							GuardRender("Render callback", callback, this->GetLogChannel().c_str());
						}
					}

					this->Components.Render("Present/CUiContext/Components");

					PROFILE_SCOPE("Present/CUiContext/Modals");
					this->Modals.Render();
				}
			}
			else
			{
				PROFILE_SCOPE("Present/CUiContext/Modals");
				this->Modals.Render();
			}

			{
				PROFILE_SCOPE("Present/CUiContext/EndFrame");
				this->Input.RenderCandidates();
				ImGui::EndFrame();
				ImGui::Render();
				this->FontManager.CollectMissingGlyphs(ImGui::GetDrawData());
				this->Input.SyncTextInput(this->RenderContext->Window.Handle);
			}

			{
				PROFILE_SCOPE("Present/CUiContext/Draw");
				this->Backend.Draw(ImGui::GetDrawData());
			}
		}

		PROFILE_SCOPE("Present/CUiContext/PostRender");

		for (GUI_RENDER callback : this->RenderMgr.GetRenderCallbacks(ERenderType::PostRender))
		{
			PROFILE_SCOPE("Render/PostRender/" + Raidcore::Engine::Diagnostics::GetModuleName(callback));
			GuardRender("PostRender callback", callback, this->GetLogChannel().c_str());
		}
	}

	void CUiContext::OnAddonDestroying(Engine::IAddon* aAddon)
	{
		/* OnPresentNotify holds it for the whole UI pass. */
		const std::lock_guard<std::mutex> lock = this->RenderMgr.Lock();
	}

	void CUiContext::OnSwapChainNotify()
	{
		this->Backend.ReleaseRenderTarget();
	}

	void CUiContext::OnResizeNotify(uint32_t aWidth, uint32_t aHeight)
	{
		this->Backend.ReleaseRenderTarget();
	}

	void CUiContext::OnWindowNotify()
	{
		this->Backend.Initialize();
	}

	bool CUiContext::IsBackendInitialized() const
	{
		return this->Backend.IsInitialized();
	}

	void CUiContext::OnFontUpdateNotify(const char* aIdentifier, ImFont* aFont)
	{
		std::string_view id = aIdentifier;

		if (id == "FONT_DEFAULT")
		{
			ImGui::GetIO().FontDefault = aFont;
		}
	}

	void CUiContext::OnFontAtlasUpdateNotify(UI::EFontsUpdate aUpdate)
	{
		if (aUpdate == UI::EFontsUpdate::DefaultAtlas)
		{
			this->Backend.InvalidateFontTexture();
		}

		this->Backend.CreateFontDeviceObjects();
	}

	void CUiContext::OnLanguageUpdateNotify()
	{
		this->FontManager.SetTexts(this->Language.GetActiveTexts());
	}

	UINT CUiContext::OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam)
	{
		if (!this->Backend.IsInitialized())
		{
			return uMsg;
		}

		if (this->Input.WndProc(hWnd, uMsg, wParam, lParam) == 0)
		{
			return 0;
		}

		if (this->EscapeClose.WndProc(hWnd, uMsg, wParam, lParam) == 0)
		{
			return 0;
		}

		return uMsg;
	}

	bool CUiContext::IsLicenseAccepted()
	{
		return this->License->Accepted.Get();
	}

	UI::CLocalization* CUiContext::GetLocalization()
	{
		return &this->Language;
	}

	UI::CFontManager* CUiContext::GetFontManager()
	{
		return &this->FontManager;
	}

	UI::CScaling* CUiContext::GetScaling()
	{
		return &this->Scaling;
	}

	CUiInput* CUiContext::GetInput()
	{
		return &this->Input;
	}

	UI::CBackdrop* CUiContext::GetBackdrop()
	{
		return this->Backend.GetBackdrop();
	}

	UI::CModalMgr* CUiContext::GetModals()
	{
		return &this->Modals;
	}

	UI::CComponentMgr* CUiContext::GetComponents()
	{
		return &this->Components;
	}

	UI::CRenderMgr* CUiContext::GetRenderMgr()
	{
		return &this->RenderMgr;
	}

	UI::CBindsMgr* CUiContext::GetBinds()
	{
		return &this->Binds;
	}

	const std::filesystem::path& CUiContext::GetFontsDirectory() const
	{
		return this->FontsDirectory;
	}

	UI::CStyleMgr* CUiContext::GetStyle()
	{
		return &this->Style;
	}

	UI::CEscapeClosing* CUiContext::GetEscapeClosingService()
	{
		return &this->EscapeClose;
	}

	std::filesystem::path CUiContext::GetUserFont() const
	{
		std::string fontFile = this->FontManager.UserFont.Get();

		if (fontFile.empty() || !std::filesystem::exists(this->FontsDirectory / fontFile)) { return {}; }

		return this->FontsDirectory / fontFile;
	}

	void CUiContext::LoadFonts()
	{
		std::filesystem::path fontPath = this->GetUserFont();

		this->FontManager.SetGlyphCache(this->GlyphCache);

		/* Before the system fonts: they have glyphs of their own in the private use area. */
		FallbackStyle_t iconStyle{};
		iconStyle.SizeScale      = 0.85f;
		iconStyle.IsFixedWidth   = true;
		iconStyle.IsCentered     = true;
		iconStyle.OversampleH    = 3; /* Thin strokes fall apart without it; icons are few glyphs, so it costs little. */
		iconStyle.FirstCodepoint = ICON_MIN_FA;
		iconStyle.LastCodepoint  = ICON_MAX_16_FA;
		this->FontManager.AddFallbackFont(Resources::FontAwesome7Solid, iconStyle);

		iconStyle.FirstCodepoint = ICON_MIN_FAB;
		iconStyle.LastCodepoint  = ICON_MAX_16_FAB;
		this->FontManager.AddFallbackFont(Resources::FontAwesome7Brands, iconStyle);

		/* None of the embedded fonts has CJK glyphs. System fonts are not redistributed and add nothing to the binary. */
		wchar_t windowsDir[MAX_PATH]{};
		if (GetWindowsDirectoryW(windowsDir, MAX_PATH))
		{
			std::filesystem::path systemFonts = std::filesystem::path(windowsDir) / "Fonts";
			this->FontManager.AddFallbackFont(systemFonts / "msyh.ttc");   /* Microsoft YaHei: Chinese, kana */
			this->FontManager.AddFallbackFont(systemFonts / "malgun.ttf"); /* Malgun Gothic: Hangul */
		}

		/* add user font */
		bool hasUserFont = false;
		float storedFontSz = this->FontManager.FontSize.Get();
		storedFontSz = min(max(storedFontSz, 1.0f), 50.0f);

		if (!fontPath.empty())
		{
			this->FontManager.ReplaceFont("FONT_DEFAULT", storedFontSz, fontPath.string().c_str(), nullptr);
			hasUserFont = true;
		}

		/* add default font for monospace */
		this->FontManager.AddDefaultFont();

		if (!hasUserFont)
		{
			this->FontManager.ResizeFont("FONT_DEFAULT", storedFontSz);
		}

		/* Same face as FONT_DEFAULT, so headings keep the user's font. */
		if (hasUserFont)
		{
			this->FontManager.ReplaceFont("FONT_DEFAULT_BIG", storedFontSz * FONT_BIG_SCALE, fontPath.string().c_str(), nullptr);
		}
		else
		{
			this->FontManager.ReplaceFont("FONT_DEFAULT_BIG", storedFontSz * FONT_BIG_SCALE, Resources::FontInter, nullptr);
		}

		for (const std::unique_ptr<UI::IFontSet>& fontSet : this->FontSets)
		{
			fontSet->Load(fontPath);
		}
	}
}
