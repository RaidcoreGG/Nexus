///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptAppearance.cpp
/// Description  :  Appearance page of the options: font, background blur and style presets.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptAppearance.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "Core/Platform/Common/Path.h"
#include "Core/Platform/Common/Time.h"
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	/* Seconds between directory scans while a selector is open. */
	constexpr long long POLL_INTERVAL = 10;

	COptAppearancePage::COptAppearancePage(StyleSession_t* aSession)
		: Session(aSession)
	{
	}

	void COptAppearancePage::Render()
	{
		static CMainWindow* mainWindow = GW2::CContext::GetContext()->GetUIContext()->GetMainWindow();

		RenderStylePage(*this->Session, [this]()
		{
			this->RenderFont();

			SectionHeader(Lang::Options::UiUx.Text());

			bool backgroundBlur = mainWindow->BackgroundBlur.Get();
			if (SettingToggle(Lang::Options::BackgroundBlur.Text(), Lang::Options::BackgroundBlurHint.Text(), &backgroundBlur))
			{
				mainWindow->BackgroundBlur.Set(backgroundBlur);
			}

			this->RenderPresets();
		});
	}

	void COptAppearancePage::RenderFont()
	{
		static UI::CUiContext*   uictx   = GW2::CContext::GetContext()->GetUIContext();
		static UI::CFontManager* fontMgr = uictx->GetFontManager();

		SectionHeader(Lang::Options::Font.Text());

		std::string fontFile = fontMgr->UserFont.Get();
		if (fontFile.empty()) { fontFile = "Default"; }

		BeginSetting(Lang::Options::Font.Text());
		if (ImGui::BeginCombo("##FontSelector", fontFile.c_str()))
		{
			long long now = Core::Time::GetTimestamp();
			if (now - this->FontsPolled > POLL_INTERVAL)
			{
				this->PopulateFonts();
				this->FontsPolled = now;
			}

			for (const std::filesystem::path& font : this->Fonts)
			{
				std::string filename = font.filename().string();

				if (ImGui::Selectable(font.stem().string().c_str(), filename == fontFile) && filename != fontFile)
				{
					fontMgr->UserFont.Set(filename);
					uictx->LoadFonts();
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();

		float fontSize = fontMgr->FontSize.Get();
		BeginSetting(Lang::Options::FontSize.Text());
		if (ImGui::InputFloat("##FontSizeInput", &fontSize, 0.0f, 0.0f, "%.1f", ImGuiInputTextFlags_EnterReturnsTrue))
		{
			fontSize = std::clamp(fontSize, 1.0f, 50.0f);

			fontMgr->FontSize.Set(fontSize);

			ImGuiContext* imguictx = ImGui::GetCurrentContext();
			imguictx->FontSize = fontSize;

			fontMgr->ResizeFont("FONT_DEFAULT", imguictx->FontSize);
			fontMgr->ResizeFont("FONT_DEFAULT_BIG", imguictx->FontSize * FONT_BIG_SCALE);
		}
		EndSetting();
	}

	void COptAppearancePage::RenderPresets()
	{
		static UI::CUiContext* uictx = GW2::CContext::GetContext()->GetUIContext();
		static std::filesystem::path s_ArcIniPath = GW2::Index(GW2::EPath::DIR_ADDONS) / "arcdps/arcdps.ini";

		struct Preset_t
		{
			const char* Label;
			EUIStyle    Style;
			bool        IsUnsaved;
		};

		SectionHeader(Lang::Options::StyleEditor::Presets.Text());

		BeginSetting(Lang::Options::StyleEditor::Presets.Text());
		if (ImGui::BeginCombo("##PresetSelector", Lang::Common::Select.Text()))
		{
			const Preset_t builtIn[] = {
				{ "Nexus",                                             EUIStyle::Nexus,          false },
				{ Lang::Options::StyleEditor::ArcDpsDefault.Text(),    EUIStyle::ArcDPS_Default, true  }
			};

			for (const Preset_t& preset : builtIn)
			{
				if (ImGui::Selectable(preset.Label))
				{
					uictx->ApplyStyle(preset.Style);
					this->Session->HasUnsaved |= preset.IsUnsaved;
				}
			}

			if (std::filesystem::exists(s_ArcIniPath) && ImGui::Selectable(Lang::Options::StyleEditor::ArcDpsCurrent.Text()))
			{
				uictx->ApplyStyle(EUIStyle::ArcDPS_Current);
				this->Session->HasUnsaved = true;
			}

			ImGui::Separator();

			const Preset_t imgui[] = {
				{ "ImGui Classic", EUIStyle::ImGui_Classic, true },
				{ "ImGui Light",   EUIStyle::ImGui_Light,   true },
				{ "ImGui Dark",    EUIStyle::ImGui_Dark,    true }
			};

			for (const Preset_t& preset : imgui)
			{
				if (ImGui::Selectable(preset.Label))
				{
					uictx->ApplyStyle(preset.Style);
					this->Session->HasUnsaved = true;
				}
			}

			this->RenderStyleFiles();

			ImGui::EndCombo();
		}
		EndSetting();
	}

	void COptAppearancePage::RenderStyleFiles()
	{
		static UI::CUiContext* uictx = GW2::CContext::GetContext()->GetUIContext();

		long long now = Core::Time::GetTimestamp();
		if (now - this->StylesPolled > POLL_INTERVAL)
		{
			this->PopulateStyles();
			this->StylesPolled = now;
		}

		if (this->Styles.empty())
		{
			return;
		}

		ImGui::Separator();

		for (const std::filesystem::path& style : this->Styles)
		{
			std::string stem = style.stem().string();

			ImGui::PushID(stem.c_str());
			if (GlyphButton(ICON_FA_TRASH, Lang::Options::StyleEditor::DeletePreset.Text()))
			{
				try
				{
					std::filesystem::remove(style);
				}
				catch (...) {}

				this->StylesPolled = 0;
			}
			ImGui::PopID();

			ImGui::SameLine();
			ImGui::AlignTextToFramePadding();

			if (ImGui::Selectable(stem.c_str()))
			{
				uictx->ApplyStyle(EUIStyle::File, style.filename().string());
				this->Session->HasUnsaved = true;
			}
		}
	}

	void COptAppearancePage::PopulateFonts()
	{
		this->Fonts.clear();

		for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(GW2::Index(GW2::EPath::DIR_FONTS)))
		{
			const std::filesystem::path& path = entry.path();

			if (std::filesystem::is_directory(path)) { continue; }
			if (std::filesystem::file_size(path) == 0) { continue; }
			if (Core::HasExtension(path, L".ttf") || Core::HasExtension(path, L".otf"))
			{
				this->Fonts.push_back(path);
			}
		}
	}

	void COptAppearancePage::PopulateStyles()
	{
		this->Styles.clear();

		for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(GW2::Index(GW2::EPath::DIR_STYLES)))
		{
			const std::filesystem::path& path = entry.path();

			if (std::filesystem::is_directory(path)) { continue; }
			if (std::filesystem::file_size(path) == 0) { continue; }
			if (Core::HasExtension(path, L".imstyle180"))
			{
				this->Styles.push_back(path);
			}
		}
	}
}
