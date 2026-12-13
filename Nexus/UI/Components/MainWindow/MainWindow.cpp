///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MainWindow.cpp
/// Description  :  Contains the logic for the main Nexus UI window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "MainWindow.h"

#include <shellapi.h>

#include "imgui/ImAnimate/ImAnimate.h"
#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"
#include "imgui/imgui_internal.h"

#include "Engine/Graphics/Textures/TxLoader.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/UiContext.h"
#include "UI/Services/Localization/LoclText.h"
#include "Resources/Resources.h"
#include "SnowflakeMgr.h"
#include "UI/Controls/CtlBanner.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSideNav.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::UI
{
	constexpr ImGuiWindowFlags Flags
		= ImGuiWindowFlags_NoTitleBar
		| ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoScrollbar;

	static CMainWindow* s_MainWindow{};

	/*static*/ void CMainWindow::OnInputBind(const char* aIdentifier)
	{
		if (!aIdentifier) { return; }
		if (!s_MainWindow) { return; }

		std::string id = aIdentifier;

		if (id == UI::KB_MENU)
		{
			s_MainWindow->Activate();
		}
		else if (id == UI::KB_ADDONS)
		{
			s_MainWindow->Activate(EPage::Addons);
		}
		else if (id == UI::KB_LOG)
		{
			s_MainWindow->Activate(EPage::Log);
		}
		else if (id == UI::KB_OPTIONS)
		{
			s_MainWindow->Activate(EPage::Options);
		}
	}

	void CMainWindow::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		if (aState != GW2::EAddonStateNotify::VolatileDisabled) { return; }

		if (this->ShowAddonsAfterGameUpdate.Get())
		{
			this->Activate(EPage::Addons);
		}
	}

	CMainWindow::CMainWindow(
		const Core::Version_t&            aVersion,
		Engine::Input::CInputBindApi*     aInputBindApi,
		Engine::Graphics::CTextureLoader* aTextureService,
		GW2::CUpdater*                    aSelfUpdater,
		GW2::CConfigMgr*                  aConfigMgr,
		UI::CFontManager*                 aFontManager,
		UI::CBackdrop*                    aBackdrop
	)
		: Version(aVersion)
		, InputBindApi(aInputBindApi)
		, TextureService(aTextureService)
		, SelfUpdater(aSelfUpdater)
		, ConfigMgr(aConfigMgr)
		, FontManager(aFontManager)
		, Backdrop(aBackdrop)
		, Snowflakes(aTextureService)
	{
		this->Name = "Nexus";

		Engine::Input::CInputBindApi* ibapi = aInputBindApi;

		/* register InputBinds */
		ibapi->Register(UI::KB_MENU,    Engine::Input::EIbHandlerType::DownAsync, CMainWindow::OnInputBind, Engine::Input::Bind_t::FromVKey(Engine::Input::EModifiers::Ctrl, 'O'));
		ibapi->Register(UI::KB_ADDONS,  Engine::Input::EIbHandlerType::DownAsync, CMainWindow::OnInputBind, Engine::Input::Bind_t{});
		ibapi->Register(UI::KB_OPTIONS, Engine::Input::EIbHandlerType::DownAsync, CMainWindow::OnInputBind, Engine::Input::Bind_t{});
		ibapi->Register(UI::KB_LOG,     Engine::Input::EIbHandlerType::DownAsync, CMainWindow::OnInputBind, Engine::Input::Bind_t{});
		ibapi->Register(UI::KB_DEBUG,   Engine::Input::EIbHandlerType::DownAsync, CMainWindow::OnInputBind, Engine::Input::Bind_t{});

		if (s_MainWindow)
		{
			throw "CMainWindow already registered.";
		}

		s_MainWindow = this;

		this->Attach(GW2::ADDONSTATE_PRIO_MAINWINDOW);
	}

	CMainWindow::~CMainWindow()
	{
		this->Detach();

		this->InputBindApi->Deregister(UI::KB_MENU);
		this->InputBindApi->Deregister(UI::KB_ADDONS);
		this->InputBindApi->Deregister(UI::KB_OPTIONS);
		this->InputBindApi->Deregister(UI::KB_LOG);
		this->InputBindApi->Deregister(UI::KB_DEBUG);

		s_MainWindow = nullptr;
	}

	void CMainWindow::Render()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		/* don't continue if not visible */
		if (!this->IsVisible)
		{
			return;
		}

		ImGuiStyle& style = ImGui::GetStyle();
		ImVec2 padding = style.WindowPadding;

		float footerHeight = ImGui::GetFrameHeightWithSpacing();
		float navItemWidth = (ImGui::GetFrameHeightWithSpacing() * 1.2f);
		float sidebarWidth = (padding.x * 2) + navItemWidth;

		/* tag is 128x110 */
		float tagWidth = navItemWidth;
		float tagHeight = 55.f * (navItemWidth / 64.f);
		float headerHeight = (padding.x * 2) + tagHeight;

		float minWidth = 1000.f;
		float minHeight = 600.f + headerHeight;

		ID3D11ShaderResourceView* backdrop = this->BackgroundBlur.Get() ? this->Backdrop->Request() : nullptr;

		/* With a backdrop RenderBackdrop draws the background above the blur. */
		if (backdrop)
		{
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
		}

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(minWidth * .5f, minHeight * .5f));
		ImGui::SetNextWindowSize(ImVec2(minWidth, minHeight), ImGuiCond_FirstUseEver);
		bool isOpen = ImGui::Begin(this->Name.c_str(), (bool*)0, Flags | (this->IsHandleHeld ? 0 : ImGuiWindowFlags_NoMove));
		ImGui::PopStyleVar(2);

		if (backdrop)
		{
			ImGui::PopStyleColor();
		}

		if (isOpen)
		{
			if (backdrop)
			{
				this->RenderBackdrop(backdrop);
			}

			/* Floating separator between the side nav and the content, it does not touch the window edges. */
			/* Integer x: AddLine adds the half pixel itself, a fractional x blurs the line across two pixels. */
			ImGuiWindow* wnd   = ImGui::GetCurrentWindow();
			float        sepX  = IM_FLOOR(wnd->Pos.x + sidebarWidth);
			float        sepSz = wnd->WindowBorderSize > 0.f ? wnd->WindowBorderSize : 1.f;
			wnd->DrawList->AddLine(
				ImVec2(sepX, wnd->Pos.y + padding.y),
				ImVec2(sepX, wnd->Pos.y + wnd->Size.y - padding.y),
				ImGui::GetColorU32(ImGuiCol_Border),
				sepSz
			);

			float wndWidth = ImGui::GetWindowWidth();
			float contentHeight = ImGui::GetWindowHeight() - headerHeight;
			float contentWidth = wndWidth - sidebarWidth;

			float pageY = headerHeight + padding.y;

			ImGui::SetCursorPos(ImVec2(sidebarWidth + padding.x, pageY));
			float messageHeight = this->RenderSystemMessages(contentWidth - (padding.x * 2));

			if (messageHeight > 0.f)
			{
				pageY += messageHeight + padding.y;
			}

			ImGui::SetCursorPos(ImVec2(sidebarWidth + padding.x, pageY));
			if (ImGui::BeginChild("Page", ImVec2(contentWidth - (padding.x * 2), ImGui::GetWindowHeight() - pageY - footerHeight - padding.y), false, ImGuiWindowFlags_NoBackground))
			{
				if (UI::IPage* page = this->Pages[static_cast<size_t>(this->ActivePage)].get())
				{
					page->Render();
				}
			}
			ImGui::EndChild();

			ImGui::SetCursorPos(ImVec2(sidebarWidth, headerHeight + contentHeight - footerHeight));
			this->RenderFooter(contentWidth, footerHeight);

			ImGui::SetCursorPos(ImVec2(0, headerHeight));
			this->RenderSidebar(sidebarWidth, contentHeight);

			ImGui::SetCursorPos(ImVec2(0, 0));
			this->RenderHeader(wndWidth, headerHeight, tagWidth, tagHeight);

			if (!this->DisableFestiveFlair.Get())
			{
				this->Snowflakes.Update();
			}
		}
		ImGui::End();
	}

	void CMainWindow::RenderBackdrop(ID3D11ShaderResourceView* aBackdrop)
	{
		ImGuiWindow* wnd     = ImGui::GetCurrentWindow();
		ImVec2       display = ImGui::GetIO().DisplaySize;
		ImVec2       wndMin  = wnd->Pos;
		ImVec2       wndMax  = ImVec2(wnd->Pos.x + wnd->Size.x, wnd->Pos.y + wnd->Size.y);

		wnd->DrawList->PushClipRectFullScreen();
		wnd->DrawList->AddImageRounded(
			aBackdrop,
			wndMin,
			wndMax,
			ImVec2(wndMin.x / display.x, wndMin.y / display.y),
			ImVec2(wndMax.x / display.x, wndMax.y / display.y),
			IM_COL32_WHITE,
			wnd->WindowRounding
		);
		wnd->DrawList->AddRectFilled(wndMin, wndMax, ImGui::GetColorU32(ImGuiCol_WindowBg), wnd->WindowRounding);

		/* The border was drawn by Begin, below the backdrop. */
		if (wnd->WindowBorderSize > 0.f)
		{
			wnd->DrawList->AddRect(wndMin, wndMax, ImGui::GetColorU32(ImGuiCol_Border), wnd->WindowRounding, ImDrawCornerFlags_All, wnd->WindowBorderSize);
		}

		wnd->DrawList->PopClipRect();
	}

	void CMainWindow::RenderSidebar(float aWidth, float aHeight)
	{
		ImVec2 padding = ImGui::GetStyle().WindowPadding;

		if (ImGui::BeginChild("Sidebar", ImVec2(aWidth, aHeight), false, ImGuiWindowFlags_NoBackground))
		{
			float navSize = aWidth - (padding.x * 2);
			float navY    = padding.y;

			ImFont* iconFont = this->FontManager->GetFont("FONT_DEFAULT_BIG");

			for (size_t i = 0; i < this->Pages.size(); i++)
			{
				UI::IPage*  page     = this->Pages[i].get();

				/* Optional pages, e.g. the debug page, are not set. */
				if (!page) { continue; }

				const char* glyph    = page->GetIconGlyph() ? page->GetIconGlyph() : ICON_FA_WINDOW_MAXIMIZE;
				bool        isActive = this->ActivePage == static_cast<EPage>(i);

				ImGui::SetCursorPos(ImVec2(padding.x, navY));

				ImGui::PushID(static_cast<int>(i));
				if (iconFont) { ImGui::PushFont(iconFont); }
				bool isClicked = SideNavIcon("##Page", glyph, nullptr, isActive, navSize);
				if (iconFont) { ImGui::PopFont(); }
				ImGui::PopID();

				ImGui::TooltipGeneric(page->GetTitle());

				if (isClicked)
				{
					this->ActivePage = static_cast<EPage>(i);
				}

				navY += navSize + padding.y;
			}
		}
		ImGui::EndChild();
	}

	void CMainWindow::RenderHeader(float aWidth, float aHeight, float aTagWidth, float aTagHeight)
	{

		ImGuiStyle& style = ImGui::GetStyle();

		if (ImGui::BeginChild("Header", ImVec2(aWidth, aHeight), false, ImGuiWindowFlags_NoBackground))
		{
			float offset = style.WindowPadding.x;

			if (this->Tex_RaidcoreLogo)
			{
				ImGui::SetCursorPos(ImVec2(offset, offset));
				ImGui::Image(this->Tex_RaidcoreLogo->Resource, ImVec2(aTagWidth, aTagHeight));
			}
			else
			{
				this->Tex_RaidcoreLogo = this->TextureService->GetOrCreate("RAIDCORE_LOGO", Resources::LogoRaidcore);
			}

			ImVec2 titleSz = ImGui::CalcTextSize("Nexus");
			ImGui::SetCursorPos(ImVec2(offset * 3 + aTagWidth, (aHeight - titleSz.y) / 2.0f));
			ImGui::TextUnformatted("Nexus");

			std::string version = this->Version.string();
			ImVec2 versionSz = ImGui::CalcTextSize(version.c_str());
			ImGui::SetCursorPos(ImVec2(offset * 4 + aTagWidth + titleSz.x, (aHeight - versionSz.y) / 2.0f));
			ImGui::TextDisabled("%s", version.c_str());

			ImGui::SetCursorPos(ImVec2(aWidth - ImGui::GetFrameHeight() - offset, (aHeight - ImGui::GetFrameHeight()) / 2.0f));
			if (GlyphButton(ICON_FA_XMARK))
			{
				this->IsVisible = false;
			}
		}
		this->IsHandleHeld = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
		ImGui::EndChild();
	}

	float CMainWindow::RenderSystemMessages(float aWidth)
	{
		GW2::CUpdater*   selfupdater = this->SelfUpdater;
		GW2::CConfigMgr* cfgmgr      = this->ConfigMgr;

		std::vector<GW2::SystemMessage_t> msgs = selfupdater->GetSystemMessages();

		std::vector<std::string> dismissed = this->DismissedMessages.Get();

		std::string legacyDismissed = this->DismissedMessage.Get();
		if (!legacyDismissed.empty())
		{
			dismissed.push_back(legacyDismissed);
			this->DismissedMessages.Set(dismissed);
			this->DismissedMessage.Set("");
		}

		ImVec2 start  = ImGui::GetCursorPos();
		float  height = 0.f;

		auto render = [&](const char* aId, const char* aText, ImU32 aFrom, ImU32 aTo, ImU32 aTextColor, bool* aOutDismissed)
		{
			if (height > 0.f)
			{
				height += ImGui::GetStyle().ItemSpacing.y;
			}

			ImGui::SetCursorPos(ImVec2(start.x, start.y + height));
			std::string url = Banner(aId, aText, aWidth, aFrom, aTo, aTextColor, aOutDismissed);
			height += ImGui::GetItemRectSize().y;

			return url;
		};

		if (cfgmgr->IsReadOnly())
		{
			ImU32 warning = ImGui::GetColorU32(GetNexusColor(ENexusColor::Warning));
			render("StateNotPersisted", Lang::Addons::StateNotPersisted.Text(), warning, warning, ImGui::GetColorU32(ImGuiCol_Text), nullptr);
		}

		auto toColor = [](uint32_t aRGBA, ImGuiCol aFallback)
		{
			return aRGBA
				? ImGui::ColorConvertFloat4ToU32(PaletteColor(aRGBA >> 8, (aRGBA & 0xFF) / 255.f))
				: ImGui::GetColorU32(aFallback);
		};

		for (const GW2::SystemMessage_t& msg : msgs)
		{
			/* A new id brings a dismissed message back. */
			std::string key = !msg.Id.empty() ? msg.Id : msg.Text;

			if (msg.IsDismissible && std::find(dismissed.begin(), dismissed.end(), key) != dismissed.end()) { continue; }

			bool isDismissed = false;

			std::string url = render(
				key.c_str(),
				msg.Text.c_str(),
				toColor(msg.GradientFrom, ImGuiCol_Button),
				toColor(msg.GradientTo ? msg.GradientTo : msg.GradientFrom, ImGuiCol_Button),
				toColor(msg.TextColor, ImGuiCol_Text),
				msg.IsDismissible ? &isDismissed : nullptr
			);

			/* The text comes from the API, only web links may be opened. */
			if (url.starts_with("https://") || url.starts_with("http://"))
			{
				ShellExecuteA(0, 0, url.c_str(), 0, 0, SW_SHOW);
			}

			if (isDismissed)
			{
				dismissed.push_back(key);

				/* Bounded, ids of messages long gone are dropped first. */
				if (dismissed.size() > 32)
				{
					dismissed.erase(dismissed.begin(), dismissed.end() - 32);
				}

				this->DismissedMessages.Set(dismissed);
			}
		}

		return height;
	}

	void CMainWindow::RenderFooter(float aWidth, float aHeight)
	{
		static const char* s_Copyright = reinterpret_cast<const char*>(u8"© 2021 - 2026 Raidcore");

		if (ImGui::BeginChild("Footer", ImVec2(aWidth, aHeight), false, ImGuiWindowFlags_NoBackground))
		{
			ImVec2 textSz = ImGui::CalcTextSize(s_Copyright);
			ImGui::SetCursorPos(ImVec2((aWidth - textSz.x) / 2, (aHeight - textSz.y) / 2));
			ImGui::TextUnformatted(s_Copyright);
		}
		ImGui::EndChild();
	}

	void CMainWindow::SetPage(EPage aType, std::unique_ptr<UI::IPage> aPage)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->Pages[static_cast<size_t>(aType)] = std::move(aPage);
	}

	void CMainWindow::Activate()
	{
		this->IsVisible = !this->IsVisible;
	}

	void CMainWindow::Activate(EPage aPage)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->ActivePage == aPage)
		{
			this->IsVisible = !this->IsVisible;
		}
		else
		{
			this->ActivePage = aPage;
			this->IsVisible  = true;
		}
	}
}
