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
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/UiContext.h"
#include "UI/Services/Style/StyleMgr.h"
#include "UI/Components/MainWindow/MainWindow.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	/* Seconds between directory scans while a selector is open. */
	constexpr long long POLL_INTERVAL = 10;

	COptAppearancePage::COptAppearancePage(StyleSession_t* aSession, UI::CUiContext* aUiContext, UI::CMainWindow* aMainWindow, UI::CFontManager* aFontManager)
		: Session(aSession)
		, UiContext(aUiContext)
		, MainWindow(aMainWindow)
		, FontManager(aFontManager)
	{
	}

	void COptAppearancePage::Render()
	{
		RenderStylePage(*this->Session, [this]()
		{
			this->RenderFont();

			SectionHeader(Lang::Options::UiUx.Text());

			bool backgroundBlur = this->MainWindow->BackgroundBlur.Get();
			if (SettingToggle(Lang::Options::BackgroundBlur.Text(), Lang::Options::BackgroundBlurHint.Text(), &backgroundBlur))
			{
				this->MainWindow->BackgroundBlur.Set(backgroundBlur);
			}

			this->RenderPresets();
		});
	}

	void COptAppearancePage::RenderFont()
	{
		SectionHeader(Lang::Options::Font.Text());

		std::string fontFile = this->FontManager->UserFont.Get();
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
					this->FontManager->UserFont.Set(filename);
					this->UiContext->LoadFonts();
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();

		float fontSize = this->FontManager->FontSize.Get();
		BeginSetting(Lang::Options::FontSize.Text());
		if (ImGui::InputFloat("##FontSizeInput", &fontSize, 0.0f, 0.0f, "%.1f", ImGuiInputTextFlags_EnterReturnsTrue))
		{
			fontSize = std::clamp(fontSize, 1.0f, 50.0f);

			this->FontManager->FontSize.Set(fontSize);

			ImGuiContext* imguictx = ImGui::GetCurrentContext();
			imguictx->FontSize = fontSize;

			this->FontManager->ResizeFont("FONT_DEFAULT", imguictx->FontSize);
			this->FontManager->ResizeFont("FONT_DEFAULT_BIG", imguictx->FontSize * FONT_BIG_SCALE);
		}
		EndSetting();
	}

	void COptAppearancePage::RenderPresets()
	{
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
				{ "Nexus", EUIStyle::Nexus, false }
			};

			for (const Preset_t& preset : builtIn)
			{
				if (ImGui::Selectable(preset.Label))
				{
					this->Session->Style->ApplyStyle(preset.Style);
					this->Session->HasUnsaved |= preset.IsUnsaved;
				}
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
					this->Session->Style->ApplyStyle(preset.Style);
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
				this->Session->Style->ApplyStyle(EUIStyle::File, style.filename().string());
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
