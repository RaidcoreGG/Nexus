///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsDetails.cpp
/// Description  :  Details pane of the selected installed addon.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <format>
#include <shellapi.h>
#include <unordered_set>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"

#include "AddonsCommon.h"
#include "Core/Basics/Str.h"
#include "CtlAddonToggle.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Engine/Loader/Loader.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"
#include "UI/Services/Render/RenderGuard.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Components/Modals/BindSetterModal.h"
#include "UI/Components/Modals/UninstallConfirmationModal.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	constexpr const char* CH_ADDON = "Addon";

	void CAddonsPage::RenderDetails()
	{
		AddonListing_t* selected = this->FindSelected();

		if (!selected || !selected->Addon)
		{
			ImVec2 windowSize = ImGui::GetWindowSize();
			ImVec2 textSize = ImGui::CalcTextSize(Lang::Common::NothingHere.Text());
			ImGui::SetCursorPos(ImVec2((windowSize.x - textSize.x) / 2, (windowSize.y - textSize.y) / 2));
			ImGui::TextDisabled("%s", Lang::Common::NothingHere.Text());
			return;
		}

		AddonListing_t& listing = *selected;

		/* The binds and options of the shown addon are loaded with the selection. */
		if (!this->HasContent || this->ContentID != listing.GetUniqueID())
		{
			this->SetContent(listing);
		}

		GW2::CConfigMgr* cfgmgr = this->ConfigMgr;

		ImGuiStyle& style = ImGui::GetStyle();
		float btnWidth = GetButtonWidth();
		float favSz    = ImGui::GetFrameHeight();

		GW2::CAddon*   addon  = listing.Addon;
		GW2::Config_t* config = addon->GetConfig();

		ImGui::PushID(listing.GetUniqueID().c_str());

		/* Header: name, version and author on the left, state actions on the right. */
		float actionsX = ImGui::GetWindowContentRegionMax().x - btnWidth;
		float headerX  = ImGui::GetCursorPosX();
		float headerY  = ImGui::GetCursorPosY();

		ImGui::PushTextWrapPos(actionsX - style.ItemSpacing.x - favSz - style.ItemSpacing.x);

		ImFont* titleFont = this->FontManager->GetFont("FONT_DEFAULT_BIG");
		if (titleFont) { ImGui::PushFont(titleFont); }
		ImGui::TextWrapped("%s", listing.GetName().c_str());
		if (titleFont) { ImGui::PopFont(); }
		ImGui::TooltipGeneric("%s", addon->GetLocation().string().c_str());

		if (!listing.GetVersion().empty())
		{
			float titleHeight = titleFont ? titleFont->FontSize : ImGui::GetTextLineHeight();

			ImGui::SameLine();
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + titleHeight - ImGui::GetTextLineHeight());
			ImGui::TextDisabled("%s", listing.GetVersion().c_str());
		}

		if (!listing.GetAuthor().empty())
		{
			ImGui::TextDisabled("%s", listing.GetAuthor().c_str());
		}

		ImGui::PopTextWrapPos();

		float headerEndY = ImGui::GetCursorPosY();

		if (config)
		{
			ImGui::SetCursorPos(ImVec2(actionsX - style.ItemSpacing.x - favSz, headerY));
			if (GlyphButton(ICON_FA_THUMBTACK, Lang::Library::Favorite.Text(), config->IsFavorite, config->IsFavorite ? 0.f : PIN_UNPINNED_ANGLE))
			{
				config->IsFavorite = !config->IsFavorite;
				cfgmgr->SaveConfigs();
				this->IsStale = true;
			}
		}

		ImGui::SetCursorPos(ImVec2(actionsX, headerY));
		ImGui::BeginGroup();
		this->RenderPrimaryAction(listing, btnWidth);

		if (listing.CanUpdate())
		{
			bool isChecking = addon->IsCheckingForUpdates();
			bool isBusy     = isChecking || addon->GetRunningAction() == GW2::EAddonAction::Update;

			const char* label = addon->IsUpdateAvailable()
				? Lang::Addons::Update.Text()
				: (isChecking ? Lang::Addons::CheckingForUpdates.Text() : Lang::Addons::CheckForUpdates.Text());

			if (isBusy) { ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha * 0.5f); }

			if (ImGui::Button(label, ImVec2(btnWidth, 0)) && !isBusy)
			{
				if (addon->IsUpdateAvailable())
				{
					addon->Update();
				}
				else
				{
					addon->CheckUpdate();
				}
			}

			if (isBusy) { ImGui::PopStyleVar(); }

			if (addon->IsStateLocked() && addon->IsLoaded())
			{
				ImGui::TooltipGeneric("%s", Lang::Addons::LockedUpdateRestart.Text());
			}
		}
		ImGui::EndGroup();

		ImGui::SetCursorPos(ImVec2(headerX, (std::max)(headerEndY, ImGui::GetCursorPosY())));

		/* Badges and links belong to the addon, so they stay above the tabs. */
		ImGui::Spacing();
		this->RenderBadges(listing);

		std::string repositoryURL = listing.HasLibDef ? listing.LibraryDef.DownloadURL : addon->GetProjectPageURL();
		std::string pageURL       = listing.HasLibDef ? listing.LibraryDef.PageURL : "";

		if (Core::Str::Contains(repositoryURL, "https://github.com") || !pageURL.empty())
		{
			if (Core::Str::Contains(repositoryURL, "https://github.com"))
			{
				if (ImGui::Button(Lang::Library::GitHub.Text(), ImVec2(btnWidth, 0)))
				{
					ShellExecuteA(0, 0, repositoryURL.c_str(), 0, 0, SW_SHOW);
				}
				ImGui::SameLine();
			}

			if (!pageURL.empty())
			{
				if (ImGui::Button(Lang::Library::MoreInfo.Text(), ImVec2(btnWidth, 0)))
				{
					ShellExecuteA(0, 0, pageURL.c_str(), 0, 0, SW_SHOW);
				}
			}
			else
			{
				ImGui::NewLine();
			}
		}

		ImGui::PopID();

		ImGui::Spacing();

		/* Outside the addon's id, so the selected tab stays when another addon is selected. */
		if (!ImGui::BeginTabBar("DetailsTabs"))
		{
			return;
		}

		if (ImGui::BeginIconTabItem(ICON_FA_CIRCLE_INFO, Lang::Library::TabGeneral.Text()))
		{
			ImGui::PushID(listing.GetUniqueID().c_str());
			this->RenderGeneralTab(listing);
			ImGui::PopID();

			ImGui::EndTabItem();
		}

		/* Only tabs with content. Settings and binds exist only while the addon is loaded. */
		if (addon->IsLoaded())
		{
			UI::GUI_RENDER optionsRender = this->FindOptionsRender(addon);

			/* Not inside the addon's id, the ids of its own options must stay as they are. */
			if (optionsRender && ImGui::BeginIconTabItem(ICON_FA_SLIDERS, Lang::Library::TabSettings.Text()))
			{
				PROFILE_SCOPE("Render/OptionsRender/" + Raidcore::Engine::Diagnostics::GetModuleName(optionsRender));
				GuardRender("OptionsRender callback", optionsRender, CH_ADDON);
				ImGui::EndTabItem();
			}

			if (!this->AddonData.InputBinds.empty() && ImGui::BeginIconTabItem(ICON_FA_KEYBOARD, Lang::Binds::Keybinds.Text()))
			{
				this->RenderInputBindsTable(this->AddonData.InputBinds);
				ImGui::EndTabItem();
			}
		}

		if (this->Profiler && this->Profiler->IsEnabled() && ImGui::BeginIconTabItem(ICON_FA_GAUGE_HIGH, "Profiler"))
		{
			ImGui::PushID(listing.GetUniqueID().c_str());
			this->RenderProfilerTab(addon);
			ImGui::PopID();

			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}

	void CAddonsPage::RenderGeneralTab(AddonListing_t& aListing)
	{
		GW2::CConfigMgr* cfgmgr = this->ConfigMgr;
		Engine::CLoader* loader = this->Loader;

		ImGuiStyle& style = ImGui::GetStyle();

		GW2::CAddon*   addon  = aListing.Addon;
		GW2::Config_t* config = addon->GetConfig();

		/* Description */
		SectionHeader(Lang::Library::SectionDescription.Text());

		/* A current duplicate has its own hint below. */
		std::string loadError = aListing.IsDuplicate ? "" : GetLoadErrorText(addon);

		/* The requested revision replaces the description, which an addon of another API revision may not describe correctly. */
		if (!aListing.GetDesc().empty() && addon->GetLoadError() != GW2::ELoadError::WrongAPI)
		{
			ImGui::TextWrapped("%s", aListing.GetDesc().c_str());
		}

		if (!loadError.empty())
		{
			ImGui::PushStyleColor(ImGuiCol_Text, PaletteColor(RC_ERROR));
			ImGui::TextWrapped("%s", loadError.c_str());
			ImGui::PopStyleColor();
		}

		if (addon->IsVersionDisabled())
		{
			ImGui::PushStyleColor(ImGuiCol_Text, PaletteColor(RC_WARNING));
			ImGui::TextWrapped("%s", Lang::Addons::DisabledUntilUpdateHint.Text());
			ImGui::PopStyleColor();
		}

		if (aListing.IsDuplicate)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, PaletteColor(RC_ERROR));
			ImGui::TextWrapped("%s", Lang::Addons::DuplicateHint.Text());
			ImGui::PopStyleColor();
			ImGui::TextDisabled("%s", addon->GetLocation().filename().string().c_str());
		}
		/* Its settings and keybinds tabs only appear once it is loaded. */
		else if (addon->HasInterface(GW2::EAddonInterfaces::Nexus) && !addon->IsLoaded() && loadError.empty())
		{
			ImGui::TextDisabled("%s", Lang::Addons::LoadToConfigure.Text());
		}

		this->RenderMeta(aListing);

		ImGui::PushTextWrapPos(0.f);
		ImGui::TextDisabled(ICON_FA_FOLDER " %s", Core::Str::ConvertMBToUTF8(addon->GetLocation().string()).c_str());
		ImGui::PopTextWrapPos();

		/* Dependencies */
		if (aListing.HasLibDef && !aListing.LibraryDef.Dependencies.empty())
		{
			SectionHeader(Lang::Library::SectionDependencies.Text());

			for (const GW2::LibraryDependency_t& dep : aListing.LibraryDef.Dependencies)
			{
				auto it = this->LibraryEntries.find(dep.Signature);
				std::string name = it != this->LibraryEntries.end() ? it->second.Name : std::format("0x{:08X}", dep.Signature);

				if (loader->IsTrackedSafe(dep.Signature))
				{
					ImGui::TextColored(PaletteColor(RC_SUCCESS), ICON_FA_CHECK);
				}
				else
				{
					ImGui::TextColored(dep.IsRequired ? PaletteColor(RC_WARNING) : style.Colors[ImGuiCol_TextDisabled], ICON_FA_XMARK);
				}

				ImGui::SameLine();
				ImGui::TextUnformatted(name.c_str());

				if (!dep.IsRequired)
				{
					ImGui::SameLine();
					ImGui::TextDisabled("%s", Lang::Library::DependencyOptional.Text());
				}
			}
		}

		if (!config || !addon->SupportsLoading()) { return; }

		/* Manage */
		SectionHeader(Lang::Library::SectionManage.Text());

		if (aListing.CanUpdate())
		{
			const char* updateMode = "(null)";

			switch (config->UpdateMode)
			{
				case GW2::EUpdateMode::Background: { updateMode = Lang::Addons::UpdateModeBackground.Text(); break; }
				case GW2::EUpdateMode::Notify:     { updateMode = Lang::Addons::UpdateModeNotify.Text();     break; }
				case GW2::EUpdateMode::Automatic:  { updateMode = Lang::Addons::UpdateModeAutomatic.Text();  break; }
				default: break;
			}

			BeginSetting(Lang::Library::UpdateMode.Text());
			if (ImGui::BeginCombo("##UpdateModeSelector", updateMode))
			{
				static const std::pair<GW2::EUpdateMode, const UI::CText*> s_Modes[] =
				{
					{ GW2::EUpdateMode::Background, &Lang::Addons::UpdateModeBackground },
					{ GW2::EUpdateMode::Notify,     &Lang::Addons::UpdateModeNotify     },
					{ GW2::EUpdateMode::Automatic,  &Lang::Addons::UpdateModeAutomatic  }
				};

				for (const auto& [mode, label] : s_Modes)
				{
					if (ImGui::Selectable(label->Text(), config->UpdateMode == mode))
					{
						config->UpdateMode = mode;
						cfgmgr->SaveConfigs();
					}
				}

				ImGui::EndCombo();
			}
			EndSetting();
		}

		if (addon->SupportsPreReleases())
		{
			if (SettingToggle(Lang::Addons::AllowPreRelease.Text(), nullptr, &config->AllowPreReleases))
			{
				cfgmgr->SaveConfigs();
			}
		}

		const char* lockedHint = addon->IsStateLocked() ? Lang::Addons::LockedStateRestart.Text() : nullptr;

		bool disableUntilUpdate = addon->IsVersionDisabled();
		if (SettingToggle(Lang::Addons::DisableUntilUpdate.Text(), lockedHint, &disableUntilUpdate))
		{
			this->IsStale = true;

			if (disableUntilUpdate)
			{
				config->DisableVersion = addon->GetMD5().string();
			}
			else
			{
				config->DisableVersion.clear();
			}
			cfgmgr->SaveConfigs();

			if (disableUntilUpdate)
			{
				addon->Unload();
			}
		}

		ImGui::Spacing();

		if (ImGui::Button(Lang::Addons::Uninstall.Text(), ImVec2(GetButtonWidth(), 0)))
		{
			this->Modals.Uninstall->Open(aListing.GetName(), addon->GetLocation(), [this](UI::EModalResult aResult) { this->OnUninstallResult(aResult); });
		}
		if (addon->IsFileLocked())
		{
			ImGui::TooltipGeneric("%s", Lang::Addons::LockedUninstallRestart.Text());
		}
	}

	void CAddonsPage::RenderBadges(const AddonListing_t& aAddonData)
	{
		const float maxWidth = ImGui::GetContentRegionAvail().x;
		const float spacing  = ImGui::GetFontSize() * 0.25f;
		float lineWidth = 0;

		/* Badges are single items, so they wrap by hand. */
		auto next = [&](const char* aIcon, const char* aLabel)
		{
			float width = CalcBadgeSize(aIcon, aLabel).x;

			if (lineWidth > 0 && lineWidth + spacing + width <= maxWidth)
			{
				ImGui::SameLine(0, spacing);
				lineWidth += spacing + width;
			}
			else
			{
				lineWidth = width;
			}
		};

		std::string parent = this->GetParentName(aAddonData);

		if (!parent.empty())
		{
			std::string label = FormatText(Lang::Library::BadgeExtends, parent);

			next(ICON_FA_PUZZLE_PIECE, label.c_str());
			Badge(ICON_FA_PUZZLE_PIECE, label.c_str(), EBadgeStyle::Neutral);
		}

		if (aAddonData.IsDuplicate)
		{
			next(ICON_FA_CLONE, Lang::Addons::BadgeDuplicate.Text());
			Badge(ICON_FA_CLONE, Lang::Addons::BadgeDuplicate.Text(), EBadgeStyle::Error);
			ImGui::TooltipGeneric("%s", Lang::Addons::DuplicateHint.Text());
		}

		if (aAddonData.Addon && aAddonData.Addon->GetLoadError() != GW2::ELoadError::None && !aAddonData.IsDuplicate)
		{
			next(ICON_FA_CIRCLE_EXCLAMATION, Lang::Addons::BadgeLoadError.Text());
			Badge(ICON_FA_CIRCLE_EXCLAMATION, Lang::Addons::BadgeLoadError.Text(), EBadgeStyle::Error);
			ImGui::TooltipGeneric("%s", GetLoadErrorText(aAddonData.Addon).c_str());
		}

		if (aAddonData.Addon && AddonToggleCtl::IsPendingRestart(aAddonData.Addon))
		{
			next(ICON_FA_CLOCK_ROTATE_LEFT, Lang::Addons::BadgeRestartPending.Text());
			Badge(ICON_FA_CLOCK_ROTATE_LEFT, Lang::Addons::BadgeRestartPending.Text(), EBadgeStyle::Warning);
			ImGui::TooltipGeneric("%s", AddonToggleCtl::IsEnabled(aAddonData.Addon)
				? Lang::Addons::LoadDeferredHint.Text()
				: Lang::Addons::DisableDeferredHint.Text());
		}
		else if (aAddonData.Addon && aAddonData.Addon->IsStateLocked())
		{
			next(ICON_FA_LOCK, Lang::Addons::BadgeLocked.Text());
			Badge(ICON_FA_LOCK, Lang::Addons::BadgeLocked.Text(), EBadgeStyle::Neutral);
			ImGui::TooltipGeneric("%s", Lang::Addons::LockedStateRestart.Text());
		}

		if (aAddonData.Addon && aAddonData.Addon->IsUpdateAvailable())
		{
			next(ICON_FA_DOWNLOAD, Lang::Library::BadgeUpdate.Text());
			Badge(ICON_FA_DOWNLOAD, Lang::Library::BadgeUpdate.Text(), EBadgeStyle::Success);
		}

		if (!aAddonData.HasLibDef)
		{
			/* Only claim an installed addon is unlisted once the library is known. */
			if (aAddonData.Addon && aAddonData.Addon->SupportsLoading() && this->HasLibrary)
			{
				next(ICON_FA_TRIANGLE_EXCLAMATION, Lang::Library::BadgeUnlisted.Text());
				Badge(ICON_FA_TRIANGLE_EXCLAMATION, Lang::Library::BadgeUnlisted.Text(), EBadgeStyle::Warning);
				ImGui::TooltipGeneric("%s", Lang::Library::Unclassified.Text());
			}
			return;
		}

		const GW2::LibraryAddon_t& lib = aAddonData.LibraryDef;

		for (const ClassificationBadge_t& badge : GetClassificationBadges())
		{
			if (!lib.HasClassification(badge.Flag)) { continue; }

			next(badge.Icon, badge.Label->Text());
			Badge(badge.Icon, badge.Label->Text(), EBadgeStyle::Important);
			ImGui::TooltipGeneric("%s\n%s", badge.Hint->Text(), Lang::Library::PolicyHint.Text());

			if (ImGui::IsItemClicked())
			{
				ShellExecuteA(0, 0, ADDON_POLICY_URL, 0, 0, SW_SHOW);
			}
		}
	}

	void CAddonsPage::RenderMeta(const AddonListing_t& aAddonData)
	{
		if (!aAddonData.HasLibDef) { return; }

		const GW2::LibraryAddon_t& lib = aAddonData.LibraryDef;

		if (lib.DownloadCount > 0)
		{
			ImGui::TextDisabled(ICON_FA_DOWNLOAD " %s", FormatText(Lang::Library::DownloadCount, FormatCount(lib.DownloadCount)).c_str());
			ImGui::TooltipGeneric("%s", FormatText(Lang::Library::DownloadCount, lib.DownloadCount).c_str());
		}

		if (lib.LastUpdated > 0)
		{
			ImGui::TextDisabled(ICON_FA_CLOCK " %s", FormatUpdated(lib.LastUpdated).c_str());
		}
	}

	void CAddonsPage::RenderInputBindsTable(const std::unordered_map<std::string, UI::InputBindPacked_t>& aInputBinds)
	{
		float keyWidth = ImGui::GetFontSize() * 10.f;

		CSettingColumns columns({ { Lang::Binds::Keybinds.Text(), keyWidth } });

		ImGui::Spacing();
		columns.RenderTitles();

		std::vector<std::pair<std::string, const std::pair<const std::string, UI::InputBindPacked_t>*>> sorted;

		for (const auto& entry : aInputBinds)
		{
			sorted.emplace_back(this->Language->Translate(entry.first.c_str()), &entry);
		}

		std::sort(sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });

		for (const auto& [name, entry] : sorted)
		{
			ImGui::PushID(entry->first.c_str());
			columns.BeginRow(name.c_str());

			columns.Column(0);
			if (ImGui::Button(entry->second.KeysText.c_str(), ImVec2(keyWidth, 0.f)))
			{
				this->Modals.BindSetter->Open(entry->first);
			}

			columns.EndRow();
			ImGui::PopID();
		}
	}
}
