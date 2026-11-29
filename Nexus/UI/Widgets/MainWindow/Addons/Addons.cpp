///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addons.cpp
/// Description  :  Contains the content of the addons window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <array>
#include <format>
#include <shellapi.h>
#include <unordered_set>

#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"

#include "imgui/FontAwesome/IconsFontAwesome7.h"

#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Host/GW2/Context.h"
#include "UI/Controls/CtlBadge.h"
#include "Host/GW2/Index/Index.h"
#include "CtlAddonToggle.h"
#include "Resources/Resources.h"
#include "Core/Basics/Str.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::UI
{
	CAddonsWindow::CAddonsWindow(EAddonsPage aPage) : Page(aPage)
	{
		this->Name           = aPage == EAddonsPage::Library ? "Library" : "Addons";
		this->DisplayName    = aPage == EAddonsPage::Library ? Lang::Nav::Library : Lang::Nav::Addons;
		this->IconIdentifier = "ICON_ADDONS";
		this->IconEntry      = &Resources::IconAddons;
		this->IsHost         = true;
		this->IsAnchored     = true;

		this->Invalidate();

		this->Attach(GW2::ADDONSTATE_PRIO_ADDONSWINDOW);
	}

	CAddonsWindow::~CAddonsWindow()
	{
		this->Detach();
	}

	void CAddonsWindow::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		this->Invalidate(static_cast<signed int>(aSignature));
	}

	void CAddonsWindow::Invalidate()
	{
		this->IsInvalid = true;
	}

	void CAddonsWindow::Invalidate(signed int aAddonID)
	{
		this->IsInvalid = true;

		if (this->AddonData.GetSig() == aAddonID)
		{
			this->AddonData.OptionsRender = nullptr;
		}
	}

	void CAddonsWindow::SetContent(AddonListing_t& aAddonData)
	{
		GW2::CContext* ctx = GW2::CContext::GetContext();
		UI::CUiContext* uictx = ctx->GetUIContext();

		this->AddonData = aAddonData;
		this->AddonData.InputBinds = uictx->GetInputBinds(this->AddonData.GetName());
		this->HasContent = true;
	}

	void CAddonsWindow::ClearContent()
	{
		this->AddonData.InputBinds.clear();
		this->HasContent = false;
	}

	static std::string FormatCount(int64_t aCount)
	{
		if (aCount >= 1000000) { return std::format("{:.1f}M", aCount / 1000000.0); }
		if (aCount >= 1000)    { return std::format("{:.1f}k", aCount / 1000.0); }
		return std::to_string(aCount);
	}

	template <typename T>
	static std::string FormatText(const UI::CText& aText, const T& aValue)
	{
		try
		{
			return std::vformat(aText.Text(), std::make_format_args(aValue));
		}
		catch (...)
		{
			return std::format("{}", aValue);
		}
	}

	static long long GetDaysSince(long long aTimestamp)
	{
		return (Core::Time::GetTimestamp() - aTimestamp) / (24 * 60 * 60);
	}

	static std::string FormatUpdated(long long aTimestamp)
	{
		long long days = GetDaysSince(aTimestamp);

		if (days < 1)   { return Lang::Library::UpdatedToday.Text(); }
		if (days < 2)   { return Lang::Library::UpdatedYesterday.Text(); }
		if (days < 30)  { return FormatText(Lang::Library::UpdatedDaysAgo, days); }
		if (days < 60)  { return Lang::Library::UpdatedMonthAgo.Text(); }
		if (days < 365) { return FormatText(Lang::Library::UpdatedMonthsAgo, days / 30); }
		if (days < 730) { return Lang::Library::UpdatedYearAgo.Text(); }
		return FormatText(Lang::Library::UpdatedYearsAgo, days / 365);
	}

	/* Short form for list rows, where the long one does not fit. */
	static std::string FormatAgo(long long aTimestamp)
	{
		long long days = GetDaysSince(aTimestamp);

		if (days < 1)   { return Lang::Library::AgoToday.Text(); }
		if (days < 30)  { return FormatText(Lang::Library::AgoDays, days); }
		if (days < 365) { return FormatText(Lang::Library::AgoMonths, days / 30); }
		return FormatText(Lang::Library::AgoYears, days / 365);
	}

	struct ClassificationBadge_t
	{
		GW2::ELibraryClassification Flag;
		const char*                 Icon;
		const UI::CText*            Label;
		const UI::CText*            Hint;
	};

	/* The same icons and wording as raidcore.gg. */
	static const std::array<ClassificationBadge_t, 3>& GetClassificationBadges()
	{
		static const std::array<ClassificationBadge_t, 3> s_Badges =
		{{
			{ GW2::ELibraryClassification::MacroUsage,   ICON_FA_ROBOT,         &Lang::Library::BadgeMacros,       &Lang::Library::MacrosHint       },
			{ GW2::ELibraryClassification::MemoryAccess, ICON_FA_MEMORY,        &Lang::Library::BadgeMemoryAccess, &Lang::Library::MemoryAccessHint },
			{ GW2::ELibraryClassification::GenAIUsage,   ICON_FA_HEXAGON_NODES, &Lang::Library::BadgeGenAI,        &Lang::Library::GenAIHint        }
		}};

		return s_Badges;
	}

	static float GetButtonWidth()
	{
		return ImGui::CalcTextSize("############").x + ImGui::GetStyle().FramePadding.x * 2;
	}

	/* The primary action of an addon: load/unload when installed, install when in the library. */
	void CAddonsWindow::RenderPrimaryAction(AddonListing_t& aAddonData, float aWidth)
	{
		static GW2::CLibraryMgr* libmgr = GW2::CContext::GetContext()->GetAddonLibrary();

		if (aAddonData.Addon)
		{
			/* The loader refuses a duplicate, a load button would do nothing. */
			if (!aAddonData.Addon->SupportsLoading() || aAddonData.IsDuplicate) { return; }

			if (ImGui::Button(AddonToggleCtl::GetButtonText(aAddonData.Addon).c_str(), ImVec2(aWidth, 0)))
			{
				/* Prompt if true, otherwise it already toggled now. */
				if (AddonToggleCtl::Toggle(aAddonData.Addon))
				{
					this->LoadConfirmationModal.SetTarget(aAddonData.Addon->GetConfig(), aAddonData.GetName(), aAddonData.Addon->GetLocation());
				}
			}
			AddonToggleCtl::Tooltip(aAddonData.Addon);
		}
		else if (aAddonData.HasLibDef)
		{
			if (libmgr->IsInstalling(aAddonData.GetSig()))
			{
				ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
				ImGui::Button(Lang::Library::Installing.Text(), ImVec2(aWidth, 0));
				ImGui::PopStyleVar();
			}
			else if (ImGui::Button(Lang::Library::Install.Text(), ImVec2(aWidth, 0)))
			{
				this->RequestInstall(aAddonData.LibraryDef);
			}
		}
	}

	void CAddonsWindow::RenderSortBar()
	{
		struct SortOption_t
		{
			EAddonsColumn    Column;
			const UI::CText* Label;
			bool             IsDescendingFirst; /* Numbers and dates start with the largest. */
		};

		static const SortOption_t s_Installed[] =
		{
			{ EAddonsColumn::Name,      &Lang::Library::ColumnName,      false },
			{ EAddonsColumn::Status,    &Lang::Library::ColumnStatus,    false },
			{ EAddonsColumn::Updated,   &Lang::Library::ColumnUpdated,   true  }
		};

		static const SortOption_t s_Library[] =
		{
			{ EAddonsColumn::Downloads, &Lang::Library::ColumnDownloads, true  },
			{ EAddonsColumn::Updated,   &Lang::Library::ColumnUpdated,   true  },
			{ EAddonsColumn::Added,     &Lang::Library::ColumnAdded,     true  },
			{ EAddonsColumn::Name,      &Lang::Library::ColumnName,      false }
		};

		const bool isLibrary = this->Page == EAddonsPage::Library;
		const SortOption_t* options = isLibrary ? s_Library : s_Installed;
		const size_t count = isLibrary ? std::size(s_Library) : std::size(s_Installed);

		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", Lang::Library::SortBy.Text());

		for (size_t i = 0; i < count; i++)
		{
			const SortOption_t& option = options[i];
			bool isActive = this->SortColumn.Get() == option.Column;
			bool isDescending = this->SortDescending.Get();

			std::string label = option.Label->Text();

			if (isActive)
			{
				label += isDescending ? " " ICON_FA_ARROW_DOWN : " " ICON_FA_ARROW_UP;
			}

			ImGui::SameLine();

			/* Regular buttons, so they follow the style's rounding; the active one highlighted. */
			if (isActive)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
			}

			ImGui::PushID(static_cast<int>(option.Column));
			bool isClicked = ImGui::Button(label.c_str());
			ImGui::PopID();

			if (isActive)
			{
				ImGui::PopStyleColor();
			}

			if (isClicked)
			{
				/* Clicking the active one reverses it, like a table header. */
				if (isActive)
				{
					this->SortDescending.Set(!isDescending);
				}
				else
				{
					this->SortColumn.Set(option.Column);
					this->SortDescending.Set(option.IsDescendingFirst);
				}

				this->Invalidate();
			}
		}
	}

	void CAddonsWindow::RenderLibraryCard(AddonListing_t& aAddonData, float aWidth)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		static GW2::CContext* ctx = GW2::CContext::GetContext();
		ImFont* titleFont = ctx->GetUIContext()->GetFontDefaultBig();

		const GW2::LibraryAddon_t& lib = aAddonData.LibraryDef;

		float titleHeight = titleFont ? titleFont->FontSize : ImGui::GetTextLineHeight();
		float cardHeight  = style.WindowPadding.y * 2 + titleHeight + style.ItemSpacing.y + ImGui::GetFrameHeight() + style.ItemSpacing.y + ImGui::GetTextLineHeightWithSpacing() * 2;

		ImVec2 start = ImGui::GetCursorPos();

		/* Above or below the visible space. */
		if (start.y + cardHeight < ImGui::GetScrollY() || start.y > ImGui::GetScrollY() + ImGui::GetWindowHeight())
		{
			ImGui::Dummy(ImVec2(aWidth, cardHeight));
			return;
		}

		std::string id = aAddonData.GetUniqueID();

		if (ImGui::BeginChild(("Card_" + id).c_str(), ImVec2(aWidth, cardHeight), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
			float btnWidth = GetButtonWidth();
			float actionsX = ImGui::GetWindowContentRegionMax().x - btnWidth;
			float textEnd  = actionsX - style.ItemSpacing.x;

			ImGui::PushClipRect(ImGui::GetWindowPos(), ImVec2(ImGui::GetWindowPos().x + textEnd, ImGui::GetWindowPos().y + cardHeight), true);

			/* Name and latest version. */
			if (titleFont) { ImGui::PushFont(titleFont); }
			ImGui::TextUnformatted(lib.Name.c_str());
			if (titleFont) { ImGui::PopFont(); }

			const std::string& version = lib.HasRelease ? lib.LatestRelease.Version : "";

			if (!version.empty())
			{
				ImGui::SameLine();
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + titleHeight - ImGui::GetTextLineHeight());
				ImGui::TextDisabled("%s", version.c_str());
			}

			/* Classification, author, downloads and last update. */
			ImGui::SetCursorPosY(style.WindowPadding.y + titleHeight + style.ItemSpacing.y);

			bool isFirst = true;
			auto next = [&isFirst]()
			{
				if (!isFirst) { ImGui::SameLine(); }
				isFirst = false;
			};

			for (const ClassificationBadge_t& badge : GetClassificationBadges())
			{
				if (!lib.HasClassification(badge.Flag)) { continue; }

				next();
				Badge(badge.Icon, badge.Label->Text(), EBadgeStyle::Important);
				ImGui::TooltipGeneric("%s\n%s", badge.Hint->Text(), Lang::Library::PolicyHint.Text());

				if (ImGui::IsItemClicked())
				{
					ShellExecuteA(0, 0, ADDON_POLICY_URL, 0, 0, SW_SHOW);
				}
			}

			std::string meta = lib.Author;

			if (lib.DownloadCount > 0)
			{
				meta += "    " ICON_FA_DOWNLOAD " " + FormatCount(lib.DownloadCount);
			}

			if (lib.LastUpdated > 0)
			{
				meta += "    " ICON_FA_CLOCK " " + FormatAgo(lib.LastUpdated);
			}

			next();
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (ImGui::GetFrameHeight() - ImGui::GetTextLineHeight()) / 2);
			ImGui::TextDisabled("%s", meta.c_str());

			/* Description, cut off by the card. */
			ImGui::SetCursorPosY(style.WindowPadding.y + titleHeight + style.ItemSpacing.y + ImGui::GetFrameHeight() + style.ItemSpacing.y);
			ImGui::PushTextWrapPos(textEnd);
			ImGui::TextWrapped("%s", lib.Description.c_str());
			ImGui::PopTextWrapPos();

			ImGui::PopClipRect();

			/* Actions */
			ImGui::SetCursorPos(ImVec2(actionsX, style.WindowPadding.y));
			this->RenderPrimaryAction(aAddonData, btnWidth);

			std::string requiredDeps = this->GetRequiredDependencies(lib);

			if (!requiredDeps.empty())
			{
				ImGui::TooltipGeneric("%s", requiredDeps.c_str());
			}

			std::string moreInfoURL = !lib.PageURL.empty() ? lib.PageURL : lib.DownloadURL;

			if (!moreInfoURL.empty())
			{
				ImGui::SetCursorPosX(actionsX);
				if (ImGui::Button(Lang::Library::MoreInfo.Text(), ImVec2(btnWidth, 0)))
				{
					ShellExecuteA(0, 0, moreInfoURL.c_str(), 0, 0, SW_SHOW);
				}
			}
		}
		ImGui::EndChild();
	}

	void CAddonsWindow::RenderSideList()
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float rowHeight     = ImGui::GetFrameHeight();
		float barWidth      = ImGui::GetFontSize() * 0.2f;
		float iconSlotWidth = ImGui::GetFontSize() * 1.1f; /* Icon fonts are fixed width, see the icon fallback style. */

		auto isFavorite = [](const AddonListing_t& aListing)
		{
			GW2::Config_t* config = aListing.Addon->GetConfig();
			return config && config->IsFavorite;
		};

		auto hasUpdate = [](const AddonListing_t& aListing)
		{
			return aListing.Addon->IsUpdateAvailable();
		};

		auto isUnlisted = [this](const AddonListing_t& aListing)
		{
			return !aListing.HasLibDef && this->HasLibrary && aListing.Addon->SupportsLoading();
		};

		auto isDuplicate = [](const AddonListing_t& aListing)
		{
			return aListing.IsDuplicate;
		};

		/* A slot only exists if at least one row fills it, so the column is as wide as needed. */
		bool hasFavoriteSlot = std::any_of(this->Addons.begin(), this->Addons.end(), isFavorite);
		bool hasUpdateSlot   = std::any_of(this->Addons.begin(), this->Addons.end(), hasUpdate);
		bool hasUnlistedSlot = std::any_of(this->Addons.begin(), this->Addons.end(), isUnlisted);
		bool hasDuplicateSlot = std::any_of(this->Addons.begin(), this->Addons.end(), isDuplicate);

		for (AddonListing_t& listing : this->Addons)
		{
			std::string id = listing.GetUniqueID();

			ImGui::PushID(id.c_str());

			ImVec2 rowStart = ImGui::GetCursorScreenPos();

			if (ImGui::Selectable("##Row", this->SelectedID == id, ImGuiSelectableFlags_AllowItemOverlap, ImVec2(0, rowHeight)))
			{
				this->SelectedID = id;
			}

			if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
			{
				this->AddonContextMenu.SetContent(listing);
			}

			ImVec2 rowEnd = ImGui::GetItemRectMax();
			ImVec2 resume = ImGui::GetCursorPos();

			/* Status strip: loaded, disabled until update, not loaded. */
			ImU32 statusCol = ImColor(85, 85, 85, 255);

			if (listing.Addon->IsLoaded())               { statusCol = ImColor(89, 172, 98, 255); }
			else if (listing.Addon->IsVersionDisabled()) { statusCol = ImColor(172, 89, 89, 255); }

			ImGui::GetWindowDrawList()->AddRectFilled(rowStart, ImVec2(rowStart.x + barWidth, rowEnd.y), statusCol);

			if (listing.Addon->IsVersionDisabled() && ImGui::IsMouseHoveringRect(rowStart, rowEnd))
			{
				ImGui::SetTooltip("%s", Lang::Addons::DisabledUntilUpdateHint.Text());
			}

			/* Indicator column: one fixed slot per indicator, so every name starts at the same x. */
			float textY = rowStart.y + (rowHeight - ImGui::GetTextLineHeight()) / 2;
			float slotX = rowStart.x + barWidth + style.ItemSpacing.x;

			auto indicator = [&](bool aHasSlot, bool aIsShown, const ImVec4& aColor, const char* aIcon, const char* aTooltip)
			{
				if (!aHasSlot) { return; }

				if (aIsShown)
				{
					ImGui::SetCursorScreenPos(ImVec2(slotX, textY));
					ImGui::TextColored(aColor, "%s", aIcon);

					/* By rect: the row's selectable owns the hover, so IsItemHovered is false on the icon. */
					if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()))
					{
						ImGui::SetTooltip("%s", aTooltip);
					}
				}

				slotX += iconSlotWidth;
			};

			indicator(hasFavoriteSlot, isFavorite(listing), ImVec4(0.93f, 0.75f, 0.25f, 1.f), ICON_FA_STAR,                 Lang::Library::Favorite.Text());
			indicator(hasUpdateSlot,   hasUpdate(listing),  ImVec4(0.33f, 0.67f, 0.40f, 1.f), ICON_FA_DOWNLOAD,             Lang::Library::BadgeUpdate.Text());
			indicator(hasUnlistedSlot, isUnlisted(listing), ImVec4(0.80f, 0.53f, 0.f, 1.f),   ICON_FA_TRIANGLE_EXCLAMATION, Lang::Library::Unclassified.Text());
			indicator(hasDuplicateSlot, isDuplicate(listing), ImVec4(0.67f, 0.f, 0.f, 1.f),  ICON_FA_CLONE,                Lang::Addons::DuplicateHint.Text());

			/* Name, clipped to the row. */
			ImGui::PushClipRect(rowStart, rowEnd, true);
			ImGui::SetCursorScreenPos(ImVec2(slotX + style.ItemSpacing.x, textY));
			ImGui::TextUnformatted(listing.GetName().c_str());
			ImGui::PopClipRect();

			ImGui::SetCursorPos(resume);

			ImGui::PopID();
		}

		if (this->Addons.empty())
		{
			ImGui::TextDisabled("%s", Lang::Addons::NoMatches.Text());
		}
	}

	AddonListing_t* CAddonsWindow::FindSelected()
	{
		for (AddonListing_t& listing : this->Addons)
		{
			if (listing.GetUniqueID() == this->SelectedID)
			{
				return &listing;
			}
		}

		return nullptr;
	}

	void CAddonsWindow::RenderDetails()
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
		if (!this->HasContent || this->AddonData.GetUniqueID() != listing.GetUniqueID())
		{
			this->SetContent(listing);
		}

		static GW2::CContext*      ctx    = GW2::CContext::GetContext();
		static GW2::CConfigMgr*    cfgmgr = ctx->GetCfgMgr();
		static UI::CTextureLoader* texapi = ctx->GetTextureService();

		static Texture_t* s_FavoriteIcon    = texapi->GetOrCreate("ICON_FAVORITE",    Resources::IconFavorite);
		static Texture_t* s_CanFavoriteIcon = texapi->GetOrCreate("ICON_CANFAVORITE", Resources::IconCanFavorite);

		if (!s_FavoriteIcon)    { s_FavoriteIcon    = texapi->GetOrCreate("ICON_FAVORITE",    Resources::IconFavorite); }
		if (!s_CanFavoriteIcon) { s_CanFavoriteIcon = texapi->GetOrCreate("ICON_CANFAVORITE", Resources::IconCanFavorite); }

		ImGuiStyle& style = ImGui::GetStyle();
		float btnWidth = GetButtonWidth();
		float favSz    = ImGui::GetFontSize() * 1.5f;

		GW2::CAddon*   addon  = listing.Addon;
		GW2::Config_t* config = addon->GetConfig();
		Texture_t*     favTex = (config && config->IsFavorite) ? s_FavoriteIcon : s_CanFavoriteIcon;

		ImGui::PushID(listing.GetUniqueID().c_str());

		/* Header: name, version and author on the left, state actions on the right. */
		float actionsX = ImGui::GetWindowContentRegionMax().x - btnWidth;
		float headerX  = ImGui::GetCursorPosX();
		float headerY  = ImGui::GetCursorPosY();

		ImGui::PushTextWrapPos(actionsX - style.ItemSpacing.x - favSz - style.ItemSpacing.x);

		ImFont* titleFont = ctx->GetUIContext()->GetFontDefaultBig();
		if (titleFont) { ImGui::PushFont(titleFont); }
		ImGui::TextWrapped("%s", listing.GetName().c_str());
		if (titleFont) { ImGui::PopFont(); }
		ImGui::TooltipGeneric("%s", addon->GetLocation().string().c_str());

		std::string byline = listing.GetVersion();

		if (!listing.GetAuthor().empty())
		{
			byline += byline.empty() ? listing.GetAuthor() : "  -  " + listing.GetAuthor();
		}

		ImGui::TextDisabled("%s", byline.c_str());
		ImGui::PopTextWrapPos();

		float headerEndY = ImGui::GetCursorPosY();

		if (config && favTex)
		{
			ImGui::SetCursorPos(ImVec2(actionsX - style.ItemSpacing.x - favSz, headerY));
			ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
			if (ImGui::IconButton(favTex->Resource, ImVec2(favSz, favSz)))
			{
				config->IsFavorite = !config->IsFavorite;
				cfgmgr->SaveConfigs();
				this->Invalidate();
			}
			ImGui::PopStyleVar();
		}

		ImGui::SetCursorPos(ImVec2(actionsX, headerY));
		ImGui::BeginGroup();
		this->RenderPrimaryAction(listing, btnWidth);

		if (addon->SupportsLoading() && addon->IsUpdateAvailable())
		{
			if (ImGui::Button(Lang::Addons::Update.Text(), ImVec2(btnWidth, 0)))
			{
				addon->Update();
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
			/* Not inside the addon's id, the ids of its own options must stay as they are. */
			if (this->AddonData.OptionsRender && ImGui::BeginIconTabItem(ICON_FA_SLIDERS, Lang::Library::TabSettings.Text()))
			{
				this->AddonData.OptionsRender();
				ImGui::EndTabItem();
			}

			if (!this->AddonData.InputBinds.empty() && ImGui::BeginIconTabItem(ICON_FA_KEYBOARD, Lang::Binds::Keybinds.Text()))
			{
				this->RenderInputBindsTable(this->AddonData.InputBinds);
				ImGui::EndTabItem();
			}
		}

		ImGui::EndTabBar();
	}

	/* A titled block within a tab: muted title and a separator. */
	static void SectionTitle(const char* aTitle)
	{
		ImGui::Spacing();
		ImGui::TextDisabled("%s", aTitle);
		ImGui::Separator();
	}

	void CAddonsWindow::RenderGeneralTab(AddonListing_t& aListing)
	{
		static GW2::CContext*   ctx    = GW2::CContext::GetContext();
		static GW2::CConfigMgr* cfgmgr = ctx->GetCfgMgr();
		static Engine::CLoader* loader = ctx->GetLoader();

		ImGuiStyle& style = ImGui::GetStyle();

		GW2::CAddon*   addon  = aListing.Addon;
		GW2::Config_t* config = addon->GetConfig();

		/* Description */
		SectionTitle(Lang::Library::SectionDescription.Text());

		if (!aListing.GetDesc().empty())
		{
			ImGui::TextWrapped("%s", aListing.GetDesc().c_str());
		}

		if (addon->IsVersionDisabled())
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.80f, 0.53f, 0.f, 1.f));
			ImGui::TextWrapped("%s", Lang::Addons::DisabledUntilUpdateHint.Text());
			ImGui::PopStyleColor();
		}

		if (aListing.IsDuplicate)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.80f, 0.27f, 0.27f, 1.f));
			ImGui::TextWrapped("%s", Lang::Addons::DuplicateHint.Text());
			ImGui::PopStyleColor();
			ImGui::TextDisabled("%s", addon->GetLocation().filename().string().c_str());
		}
		/* Its settings and keybinds tabs only appear once it is loaded. */
		else if (addon->SupportsLoading() && !addon->IsLoaded())
		{
			ImGui::TextDisabled("%s", Lang::Addons::LoadToConfigure.Text());
		}

		this->RenderMeta(aListing);

		/* Dependencies */
		if (aListing.HasLibDef && !aListing.LibraryDef.Dependencies.empty())
		{
			SectionTitle(Lang::Library::SectionDependencies.Text());

			for (const GW2::LibraryDependency_t& dep : aListing.LibraryDef.Dependencies)
			{
				auto it = this->LibraryEntries.find(dep.Signature);
				std::string name = it != this->LibraryEntries.end() ? it->second.Name : std::format("0x{:08X}", dep.Signature);

				if (loader->IsTrackedSafe(dep.Signature))
				{
					ImGui::TextColored(ImVec4(0.33f, 0.67f, 0.40f, 1.f), ICON_FA_CHECK);
				}
				else
				{
					ImGui::TextColored(dep.IsRequired ? ImVec4(0.80f, 0.53f, 0.f, 1.f) : style.Colors[ImGuiCol_TextDisabled], ICON_FA_XMARK);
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
		SectionTitle(Lang::Library::SectionManage.Text());

		const char* updateMode = "(null)";

		switch (config->UpdateMode)
		{
			case GW2::EUpdateMode::Background: { updateMode = Lang::Addons::UpdateModeBackground.Text(); break; }
			case GW2::EUpdateMode::Notify:     { updateMode = Lang::Addons::UpdateModeNotify.Text();     break; }
			case GW2::EUpdateMode::Automatic:  { updateMode = Lang::Addons::UpdateModeAutomatic.Text();  break; }
			default: break;
		}

		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(Lang::Library::UpdateMode.Text());
		ImGui::SameLine();
		ImGui::SetNextItemWidth(GetButtonWidth() * 1.5f);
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

		if (addon->SupportsPreReleases())
		{
			if (ImGui::Checkbox(Lang::Addons::AllowPreRelease.Text(), &config->AllowPreReleases))
			{
				cfgmgr->SaveConfigs();
			}
		}

		bool disableUntilUpdate = addon->IsVersionDisabled();
		if (ImGui::Checkbox(Lang::Addons::DisableUntilUpdate.Text(), &disableUntilUpdate))
		{
			this->Invalidate();

			if (disableUntilUpdate)
			{
				config->DisableVersion = addon->GetMD5().string();
				addon->Unload();
			}
			else
			{
				config->DisableVersion.clear();
			}
			cfgmgr->SaveConfigs();
		}
		if (addon->IsStateLocked())
		{
			ImGui::TooltipGeneric(Lang::Addons::LockedStateRestart.Text());
		}

		ImGui::Spacing();

		if (ImGui::Button(Lang::Addons::Uninstall.Text(), ImVec2(GetButtonWidth(), 0)))
		{
			this->UninstallConfirmationModal.SetTarget(aListing.GetName(), addon->GetLocation());
		}
		if (addon->IsStateLocked())
		{
			ImGui::TooltipGeneric(Lang::Addons::LockedStateRestart.Text());
		}
	}

	void CAddonsWindow::RenderBadges(const AddonListing_t& aAddonData)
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

		if (aAddonData.IsDuplicate)
		{
			next(ICON_FA_CLONE, Lang::Addons::BadgeDuplicate.Text());
			Badge(ICON_FA_CLONE, Lang::Addons::BadgeDuplicate.Text(), EBadgeStyle::Error);
			ImGui::TooltipGeneric("%s", Lang::Addons::DuplicateHint.Text());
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

	void CAddonsWindow::RenderMeta(const AddonListing_t& aAddonData)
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

	std::string CAddonsWindow::GetRequiredDependencies(const GW2::LibraryAddon_t& aLibraryDef) const
	{
		std::string names;

		for (const GW2::LibraryDependency_t& dep : aLibraryDef.Dependencies)
		{
			if (!dep.IsRequired) { continue; }

			auto it = this->LibraryEntries.find(dep.Signature);
			std::string name = it != this->LibraryEntries.end() ? it->second.Name : std::format("0x{:08X}", dep.Signature);

			names += names.empty() ? name : ", " + name;
		}

		if (names.empty()) { return names; }

		try
		{
			return std::vformat(Lang::Library::Requires.Text(), std::make_format_args(names));
		}
		catch (...)
		{
			return names;
		}
	}

	void CAddonsWindow::RequestInstall(const GW2::LibraryAddon_t& aLibraryDef)
	{
		GW2::CContext*    ctx    = GW2::CContext::GetContext();
		Engine::CLoader*  loader = ctx->GetLoader();
		GW2::CLibraryMgr* libmgr = ctx->GetAddonLibrary();

		std::vector<InstallDependency_t> required;
		std::vector<InstallDependency_t> optional;
		std::unordered_set<uint32_t>     seen = { aLibraryDef.Signature };

		auto makeDependency = [&](uint32_t aSignature)
		{
			InstallDependency_t dep{};
			dep.Signature = aSignature;

			auto it = this->LibraryEntries.find(aSignature);
			dep.IsListed = it != this->LibraryEntries.end();
			dep.Name     = dep.IsListed ? it->second.Name : std::format("0x{:08X}", aSignature);

			return dep;
		};

		/* Required dependencies of required dependencies are needed as well. */
		std::vector<const GW2::LibraryAddon_t*> pending = { &aLibraryDef };

		while (!pending.empty())
		{
			const GW2::LibraryAddon_t* current = pending.back();
			pending.pop_back();

			for (const GW2::LibraryDependency_t& dep : current->Dependencies)
			{
				if (!dep.IsRequired) { continue; }
				if (!seen.insert(dep.Signature).second) { continue; }
				if (loader->IsTrackedSafe(dep.Signature)) { continue; }

				required.push_back(makeDependency(dep.Signature));

				auto it = this->LibraryEntries.find(dep.Signature);
				if (it != this->LibraryEntries.end())
				{
					pending.push_back(&it->second);
				}
			}
		}

		for (const GW2::LibraryDependency_t& dep : aLibraryDef.Dependencies)
		{
			if (dep.IsRequired) { continue; }
			if (!seen.insert(dep.Signature).second) { continue; }
			if (loader->IsTrackedSafe(dep.Signature)) { continue; }

			InstallDependency_t optionalDep = makeDependency(dep.Signature);

			/* Optional ones that cannot be installed are not worth offering. */
			if (optionalDep.IsListed)
			{
				optional.push_back(optionalDep);
			}
		}

		if (required.empty() && optional.empty())
		{
			libmgr->Install({ aLibraryDef.Signature });
			return;
		}

		this->InstallConfirmationModal.SetTarget(aLibraryDef.Signature, aLibraryDef.Name, std::move(required), std::move(optional));
	}

	void CAddonsWindow::RenderContent()
	{
		if (this->IsInvalid)
		{
			static GW2::CContext* ctx = GW2::CContext::GetContext();
			static UI::CUiContext* uictx = ctx->GetUIContext();
			static UI::CEscapeClosing* escclose = uictx->GetEscapeClosingService();

			escclose->Deregister(this->GetVisibleStatePtr());
			escclose->Register(this->GetNameID().c_str(), this->GetVisibleStatePtr());

			this->PopulateAddons();

			this->IsInvalid = false;
		}

		ImVec2 region = ImGui::GetContentRegionAvail();

		ImGuiStyle& style = ImGui::GetStyle();

		if (!this->IsPoppedOut)
		{
			float btnSz = ImGui::GetFontSize() * 1.5f;
			this->FilterBarSize.x = region.x - style.ItemSpacing.x - btnSz - style.ItemSpacing.x;
		}

		this->RenderFilterBar(this->FilterBarSize);

		/* A filter change in the bar must not render the stale list this frame. */
		if (this->IsInvalid)
		{
			this->PopulateAddons();
			this->IsInvalid = false;
		}

		/* From the space actually left: the bar was drawn at last frame's height, so subtracting its new
		   one could overflow the page, show the page's scrollbar, rewrap the bar and flicker every frame. */
		float bodyHeight = ImGui::GetContentRegionAvail().y - this->ActionsBarSize.y - style.ItemSpacing.y;

		this->RenderBody(ImVec2(region.x, (std::max)(bodyHeight, 1.0f)));

		this->RenderActionsBar(this->ActionsBarSize);
	}

	void CAddonsWindow::RenderFilterBar(ImVec2& aSize)
	{
		GW2::CContext*       ctx         = GW2::CContext::GetContext();
		UI::CTextureLoader* texapi      = ctx->GetTextureService();

		ImGuiStyle& style = ImGui::GetStyle();

		/* Sized to last frame's content. A scrollbar would narrow it, rewrap the categories and change
		   the height again, which flickers every frame; without one the width and wrap stay stable. */
		if (ImGui::BeginChild("Filters", aSize, false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
			/* Static assets */
			static Texture_t* s_ClearIcon  = texapi->GetOrCreate("ICON_CLOSE",  Resources::IconClose);
			static Texture_t* s_FilterIcon = texapi->GetOrCreate("ICON_FILTER", Resources::IconFilter);

			if (!s_ClearIcon)  { s_ClearIcon  = texapi->GetOrCreate("ICON_CLOSE",  Resources::IconClose); }
			if (!s_FilterIcon) { s_FilterIcon = texapi->GetOrCreate("ICON_FILTER", Resources::IconFilter); }

			const EAddonsFilterFlags filter = this->Filter.Get();
			const bool isLibrary = this->Page == EAddonsPage::Library;

			/* Search Term, filling the row up to the buttons after it. */
			float iconBtnWidth = ImGui::GetFontSize() + style.FramePadding.x * 2;
			float trailingWidth = (iconBtnWidth + style.ItemSpacing.x) * (isLibrary ? 1 : 2);

			ImGui::SetNextItemWidth(-trailingWidth);
			if (ImGui::InputTextWithHint("##SearchTerm", Lang::Addons::Search.Text(), this->SearchBuffer.data(), this->SearchBuffer.size()))
			{
				this->SearchTerm = Core::Str::ToLower(this->SearchBuffer.c_str());
				this->Invalidate();
			}

			/* Clear Search Term */
			if (s_ClearIcon)
			{
				ImGui::SameLine();
				if (ImGui::ImageButton(s_ClearIcon->Resource, ImVec2(ImGui::GetFontSize(), ImGui::GetFontSize())))
				{
					std::fill(this->SearchBuffer.begin(), this->SearchBuffer.end(), '\0');
					this->SearchTerm.clear();
					this->Invalidate();
				}
			}

			/* Installed state filter. The library sorts in the table and filters by the categories below. */
			if (s_FilterIcon && !isLibrary)
			{
				ImGui::SameLine();

				bool isFiltered = (filter & FILTER_INSTALLED) != FILTER_INSTALLED;

				if (isFiltered)
				{
					ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_ButtonActive]);
				}

				if (ImGui::ImageButton(s_FilterIcon->Resource, ImVec2(ImGui::GetFontSize(), ImGui::GetFontSize())))
				{
					ImGui::OpenPopup("Filters");
				}

				if (isFiltered)
				{
					ImGui::PopStyleColor();
				}

				if (ImGui::BeginPopupContextItem("Filters"))
				{
					bool showEnabled = (filter & EAddonsFilterFlags::ShowEnabled) == EAddonsFilterFlags::ShowEnabled;
					if (ImGui::Checkbox(Lang::Addons::ShowEnabled.Text(), &showEnabled))
					{
						this->Filter.Set(showEnabled ? (filter | EAddonsFilterFlags::ShowEnabled) : (filter & ~EAddonsFilterFlags::ShowEnabled));
					}

					bool showDisabled = (filter & EAddonsFilterFlags::ShowDisabled) == EAddonsFilterFlags::ShowDisabled;
					if (ImGui::Checkbox(Lang::Addons::ShowDisabled.Text(), &showDisabled))
					{
						this->Filter.Set(showDisabled ? (filter | EAddonsFilterFlags::ShowDisabled) : (filter & ~EAddonsFilterFlags::ShowDisabled));
					}

					ImGui::Separator();
					ImGui::TextDisabled("%u / %u", this->Addons.size(), this->AddonsAmtUnfiltered);

					ImGui::EndPopup();
				}
			}

			if (isLibrary && !this->Categories.empty())
			{
				ImGui::Spacing();
				this->RenderCategories();
			}

			ImGui::Spacing();
			this->RenderSortBar();

			aSize.y = ImGui::GetCursorPos().y;
		}
		ImGui::EndChild();
	}

	void CAddonsWindow::RenderBody(ImVec2 aSize)
	{
		/* The library always reserves its scrollbar, so the cards keep their width when the list grows past it. */
		ImGuiWindowFlags bodyFlags = ImGuiWindowFlags_NoBackground
			| (this->Page == EAddonsPage::Library ? ImGuiWindowFlags_AlwaysVerticalScrollbar : ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

		if (ImGui::BeginChild("Body", aSize, false, bodyFlags))
		{
			if (this->Page == EAddonsPage::Library)
			{
				/* Library: one card per addon, everything at a glance. */
				if (this->Addons.empty())
				{
					ImVec2 textSize = ImGui::CalcTextSize(Lang::Addons::NoMatches.Text());
					ImGui::SetCursorPos(ImVec2((aSize.x - textSize.x) / 2, (aSize.y - textSize.y) / 2));
					ImGui::TextDisabled("%s", Lang::Addons::NoMatches.Text());
				}

				float cardWidth = ImGui::GetContentRegionAvail().x;

				for (AddonListing_t& listing : this->Addons)
				{
					this->RenderLibraryCard(listing, cardWidth);
				}
			}
			else
			{
				/* Installed: a short list to pick from and the addon's page beside it. */
				if (!this->FindSelected())
				{
					this->SelectedID = this->Addons.empty() ? "" : this->Addons.front().GetUniqueID();
				}

				float listWidth = (std::max)(aSize.x * 0.25f, ImGui::GetFontSize() * 12.f);

				if (ImGui::BeginChild("SideList", ImVec2(listWidth, aSize.y), true))
				{
					this->RenderSideList();
				}
				ImGui::EndChild();

				ImGui::SameLine();

				if (ImGui::BeginChild("Details", ImVec2(0, aSize.y), true))
				{
					this->RenderDetails();
				}
				ImGui::EndChild();
			}
		}
		ImGui::EndChild();
	}

	void CAddonsWindow::RenderCategories()
	{
		const float maxWidth = ImGui::GetContentRegionAvail().x;
		const float spacing  = ImGui::GetFontSize() * 0.25f;

		float lineWidth = 0;
		std::string toggled;

		for (const GW2::LibraryCategory_t& category : this->Categories)
		{
			bool isActive = this->CategoryFilter.contains(category.Name);

			auto count = this->CategoryCounts.find(category.Name);
			int addonCount = count != this->CategoryCounts.end() ? count->second : 0;

			/* Nothing left to install in it, unless it is still selected. */
			if (addonCount == 0 && !isActive) { continue; }

			std::string label = std::format("{} ({})", category.Name, addonCount);

			float width = CalcBadgeSize(isActive ? ICON_FA_CHECK : nullptr, label.c_str()).x;

			/* Badges are single items, so they wrap by hand. */
			if (lineWidth > 0 && lineWidth + spacing + width <= maxWidth)
			{
				ImGui::SameLine(0, spacing);
				lineWidth += spacing + width;
			}
			else
			{
				lineWidth = width;
			}

			if (isActive)
			{
				Badge(ICON_FA_CHECK, label.c_str(), category.HasColor ? EBadgeStyle::Custom : EBadgeStyle::Important, category.Color);
			}
			else
			{
				Badge(nullptr, label.c_str(), EBadgeStyle::Neutral);
			}

			if (ImGui::IsItemClicked())
			{
				toggled = category.Name;
			}
		}

		if (!toggled.empty())
		{
			if (!this->CategoryFilter.erase(toggled))
			{
				this->CategoryFilter.insert(toggled);
			}

			this->Invalidate();
		}

		/* The description only for a single category, several would just blend into a wall of text. */
		if (this->CategoryFilter.size() == 1)
		{
			auto it = std::find_if(this->Categories.begin(), this->Categories.end(), [this](const GW2::LibraryCategory_t& aCategory) {
				return this->CategoryFilter.contains(aCategory.Name);
			});

			if (it != this->Categories.end() && !it->Description.empty())
			{
				ImGui::Spacing();
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
				ImGui::TextWrapped("%s", it->Description.c_str());
				ImGui::PopStyleColor();
			}
		}
	}

	void CAddonsWindow::RenderActionsBar(ImVec2& aSize)
	{
		GW2::CContext*       ctx    = GW2::CContext::GetContext();
		UI::CTextureLoader* texapi = ctx->GetTextureService();
		Engine::CLoader*        loader = ctx->GetLoader();

		if (ImGui::BeginChild("Actions", aSize, false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
			/* Static assets */
			static Texture_t* s_ReloadIcon = texapi->GetOrCreate("ICON_REFRESH", Resources::IconRefresh);
			if (!s_ReloadIcon) { s_ReloadIcon = texapi->GetOrCreate("ICON_REFRESH", Resources::IconRefresh); }

			/* Open addons folder */
			if (ImGui::Button(Lang::Addons::OpenFolder.Text()))
			{
				std::string strAddons = GW2::Index(GW2::EPath::DIR_ADDONS).string();
				ShellExecuteA(NULL, "explore", strAddons.c_str(), NULL, NULL, SW_SHOW);
			}

			ImGui::SameLine();

			static int checkedForUpdates = -1;
			static int queuedForCheck = -1;
			static int updatedCount = -1;

			/* Update all */
			if (ImGui::Button(checkedForUpdates == -1 ? Lang::Addons::CheckForUpdates.Text() : Lang::Addons::CheckingForUpdates.Text()))
			{
				throw "Not Implemented";
				/*if (checkedForUpdates == -1)
				{
					const std::lock_guard<std::mutex> lock(loader->Mutex);
					{
						checkedForUpdates = 0;
						queuedForCheck = 0;
						updatedCount = 0;

						// pre-iterate to get the count of how many need to be checked, else one call might finish before the count can be incremented
						for (auto addon : loader->Addons)
						{
							if (nullptr == addon->Definitions) { continue; }
							queuedForCheck++;
						}

						if (queuedForCheck == 0)
						{
							checkedForUpdates = -1;
						}

						for (auto addon : loader->Addons)
						{
							if (nullptr == addon->Definitions) { continue; }

							std::filesystem::path tmpPath = addon->Path.string();

							std::thread([this, tmpPath, addon]()
							{
								AddonInfo_t addonInfo
								{
									addon->Definitions->Signature,
									addon->Definitions->Name,
									addon->Definitions->Version,
									addon->Definitions->Provider,
									addon->Definitions->UpdateLink != nullptr
										? addon->Definitions->UpdateLink
										: "",
									addon->MD5,
									addon->AllowPrereleases
								};

								CContext* ctx = CContext::GetContext();
								CUiContext* uictx = ctx->GetUIContext();
								CUpdater* updater = ctx->GetUpdater();
								CAlerts* alertctx = uictx->GetAlerts();

								if (addon->Definitions->Provider != EUpdateProvider::Self && updater->UpdateAddon(tmpPath, addonInfo, false, 5 * 60))
								{
									loader->QueueAddon(ELoaderAction::Reload, tmpPath);

									alertctx->Notify(EAlertType::Info,
										std::format("{} {}",
										addon->Definitions->Name,
										addon->State == EAddonState::LoadedLOCKED
										? Lang::Addons::UpdatedRestart.Text()
										: Lang::Addons::Updated.Text()
									).c_str()
									);

									updatedCount++;
								}
								checkedForUpdates++;

								if (checkedForUpdates == queuedForCheck)
								{
									checkedForUpdates = -1;
									queuedForCheck = 0;

									if (updatedCount == 0)
									{
										alertctx->Notify(EAlertType::Info, Lang::Addons::AllUpToDate.Text());
									}
								}
							}).detach();
						}
					}
				}*/
			}
			ImGui::TooltipGeneric(Lang::Addons::CheckForUpdatesHint.Text());

			if (s_ReloadIcon)
			{
				ImGui::SameLine();

				/* Poll changes */
				if (ImGui::ImageButton(s_ReloadIcon->Resource, ImVec2(ImGui::GetFontSize(), ImGui::GetFontSize())))
				{
					loader->NotifyChanges();
				}
			}

			aSize.y = ImGui::GetCursorPos().y;
		}
		ImGui::EndChild();
	}

	void CAddonsWindow::RenderSubWindows()
	{
		/* Both pages have the same modals and context menu, their popup ids must not collide. */
		ImGui::PushID(this->Name.c_str());

		if (this->BindSetterModal.Render() && this->BindSetterModal.GetResult() != UI::EModalResult::None)
		{
			this->Invalidate();
		}

		if (this->UninstallConfirmationModal.Render() && this->UninstallConfirmationModal.GetResult() == UI::EModalResult::OK)
		{
			this->ClearContent();
			this->Invalidate();
		}

		if (this->LoadConfirmationModal.Render() && this->LoadConfirmationModal.GetResult() == UI::EModalResult::OK)
		{
			this->Invalidate();
		}

		this->InstallConfirmationModal.Render();

		this->AddonContextMenu.Render();

		ImGui::PopID();
	}

	void CAddonsWindow::RenderInputBindsTable(const std::unordered_map<std::string, UI::InputBindPacked_t>& aInputBinds)
	{
		if (ImGui::BeginTable("table_inputbinds_addons", 2, ImGuiTableFlags_BordersInnerH))
		{
			GW2::CContext* ctx = GW2::CContext::GetContext();
			UI::CUiContext* uictx = ctx->GetUIContext();
			UI::CLocalization* langApi = uictx->GetLocalization();

			for (auto& [identifier, inputBind] : aInputBinds)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::Text(langApi->Translate(identifier.c_str()));

				ImGui::TableSetColumnIndex(1);
				ImGui::PushID(identifier.c_str());
				if (ImGui::Button(inputBind.KeysText.c_str(), ImVec2(ImGui::CalcTextSize("XXXXXXXXXXXXXXXXXXXXXXXX").x, 0.0f)))
				{
					this->BindSetterModal.SetTarget(identifier);
				}
				ImGui::PopID();
			}

			ImGui::EndTable();
		}
	}

	void CAddonsWindow::PopulateAddons()
	{
		this->Addons.clear();

		GW2::CContext*    ctx = GW2::CContext::GetContext();
		UI::CUiContext*  uictx = ctx->GetUIContext();
		Engine::CLoader*     loader = ctx->GetLoader();
		GW2::CLibraryMgr* libMgr = ctx->GetAddonLibrary();

		const EAddonsFilterFlags filter = this->Filter.Get();

		for (Engine::IAddon* addon : loader->GetAddons())
		{
			AddonListing_t addonlisting{};
			addonlisting.Addon = dynamic_cast<GW2::CAddon*>(addon);

			for (UI::GUI_RENDER renderCb : uictx->GetRenderCallbacks(ERenderType::OptionsRender))
			{
				Engine::IAddon* owner = loader->GetOwner(renderCb);
				if (addon == owner)
				{
					addonlisting.OptionsRender = renderCb;
					break;
				}
			}

			this->Addons.push_back(addonlisting);

			if (this->HasContent && this->AddonData.GetUniqueID() == addonlisting.GetUniqueID())
			{
				this->SetContent(addonlisting);
			}
		}

		std::vector<GW2::LibraryAddon_t> library = libMgr->GetLibrary();

		this->HasLibrary = !library.empty();
		this->LibraryEntries.clear();
		this->Categories = libMgr->GetCategories();

		for (const GW2::LibraryAddon_t& libaddon : library)
		{
			this->LibraryEntries.emplace(libaddon.Signature, libaddon);
		}

		for (GW2::LibraryAddon_t& libaddon : library)
		{
			bool installed = false;

			for (AddonListing_t& addonlisting : this->Addons)
			{
				if (addonlisting.GetSig() == libaddon.Signature)
				{
					installed = true;
					addonlisting.HasLibDef = true;
					addonlisting.LibraryDef = libaddon;
				}
			}

			if (!installed)
			{
				AddonListing_t addonlisting{};
				addonlisting.HasLibDef = true;
				addonlisting.LibraryDef = libaddon;
				this->Addons.push_back(addonlisting);
			}
		}

		const EAddonsPage tab = this->Page;

		/* Drop the other page's entries, so the count only sees this page. */
		std::erase_if(this->Addons, [tab](const AddonListing_t& aListing)
		{
			return tab == EAddonsPage::Installed ? !aListing.Addon : (aListing.Addon || !aListing.HasLibDef);
		});

		this->AddonsAmtUnfiltered = static_cast<uint32_t>(this->Addons.size());

		/* Counted from this page's entries: the API's counts include addons that are already installed. */
		this->CategoryCounts.clear();

		for (const AddonListing_t& listing : this->Addons)
		{
			for (const std::string& tag : listing.LibraryDef.Tags)
			{
				this->CategoryCounts[tag]++;
			}
		}

		/* Duplicates, as CAddon::LoadInternal judges them: another file with the same signature exists.
		   A loaded copy keeps running, so only copies that are not loaded are marked. */
		std::unordered_map<uint32_t, int> signatureCounts;

		for (const AddonListing_t& listing : this->Addons)
		{
			if (listing.Addon && listing.Addon->GetSignature() != 0)
			{
				signatureCounts[static_cast<uint32_t>(listing.Addon->GetSignature())]++;
			}
		}

		for (AddonListing_t& listing : this->Addons)
		{
			listing.IsDuplicate = listing.Addon
				&& !listing.Addon->IsLoaded()
				&& signatureCounts[static_cast<uint32_t>(listing.Addon->GetSignature())] > 1;
		}

		/* Last update for the Updated column: the listed release, else the file on disk. */
		for (AddonListing_t& listing : this->Addons)
		{
			if (listing.HasLibDef && listing.LibraryDef.LastUpdated > 0)
			{
				listing.LastUpdated = listing.LibraryDef.LastUpdated;
			}
			else if (listing.Addon)
			{
				std::error_code ec;
				std::filesystem::file_time_type writeTime = std::filesystem::last_write_time(listing.Addon->GetLocation(), ec);

				if (!ec)
				{
					listing.LastUpdated = std::chrono::duration_cast<std::chrono::seconds>(
						std::chrono::clock_cast<std::chrono::system_clock>(writeTime).time_since_epoch()
					).count();
				}
			}
		}

		/* Neither state selected means a filter stored from before the tabs, show both. */
		const EAddonsFilterFlags installedFilter = (filter & FILTER_INSTALLED) == EAddonsFilterFlags::None
			? FILTER_INSTALLED
			: (filter & FILTER_INSTALLED);

		for (auto it = this->Addons.begin(); it != this->Addons.end();)
		{
			bool matchesFilter = true;

			if (tab == EAddonsPage::Installed)
			{
				bool isLoaded = it->Addon->IsLoaded();

				matchesFilter = isLoaded
					? (installedFilter & EAddonsFilterFlags::ShowEnabled) == EAddonsFilterFlags::ShowEnabled
					: (installedFilter & EAddonsFilterFlags::ShowDisabled) == EAddonsFilterFlags::ShowDisabled;
			}
			else if (!this->CategoryFilter.empty())
			{
				matchesFilter = std::any_of(it->LibraryDef.Tags.begin(), it->LibraryDef.Tags.end(), [this](const std::string& aTag)
				{
					return this->CategoryFilter.contains(aTag);
				});
			}

			if (!matchesFilter)
			{
				it = this->Addons.erase(it);
			}
			else if (!this->SearchTerm.empty() &&
				!(Core::Str::Contains(Core::Str::ToLower(it->GetName()), this->SearchTerm) ||
				Core::Str::Contains(Core::Str::ToLower(it->GetDesc()), this->SearchTerm) ||
				Core::Str::Contains(Core::Str::ToLower(it->GetAuthor()), this->SearchTerm)))
			{
				/* Term matches name or description or author -> Filter */
				it = this->Addons.erase(it);
			}
			else
			{
				/* Continue to next addon listing. */
				it++;
			}
		}

		const EAddonsColumn column     = this->SortColumn.Get();
		const bool          descending = this->SortDescending.Get();

		/* Loaded, then not loaded, then disabled until update, then duplicates. */
		auto statusRank = [](const AddonListing_t& aListing)
		{
			if (!aListing.Addon)                     { return 4; }
			if (aListing.Addon->IsLoaded())          { return 0; }
			if (aListing.IsDuplicate)                { return 3; }
			if (aListing.Addon->IsVersionDisabled()) { return 2; }
			return 1;
		};

		/* Three-way comparison by the sort column, ascending. */
		auto compare = [&](const AddonListing_t& lhs, const AddonListing_t& rhs) -> int
		{
			auto threeWay = [](auto a, auto b) { return a < b ? -1 : (b < a ? 1 : 0); };

			switch (column)
			{
				case EAddonsColumn::Status:    { return threeWay(statusRank(lhs), statusRank(rhs)); }
				case EAddonsColumn::Downloads: { return threeWay(lhs.LibraryDef.DownloadCount, rhs.LibraryDef.DownloadCount); }
				case EAddonsColumn::Updated:   { return threeWay(lhs.LastUpdated, rhs.LastUpdated); }
				case EAddonsColumn::Added:     { return threeWay(lhs.LibraryDef.CreationDate, rhs.LibraryDef.CreationDate); }
				default:                       { return threeWay(Core::Str::ToLower(lhs.GetName()), Core::Str::ToLower(rhs.GetName())); }
			}
		};

		std::stable_sort(this->Addons.begin(), this->Addons.end(), [&](const AddonListing_t& lhs, const AddonListing_t& rhs)
		{
			/* Favorites stay on top of the installed addons, whatever the sort. */
			if (tab == EAddonsPage::Installed)
			{
				GW2::Config_t* lhsConfig = lhs.Addon->GetConfig();
				GW2::Config_t* rhsConfig = rhs.Addon->GetConfig();

				bool lhsFavorite = lhsConfig && lhsConfig->IsFavorite;
				bool rhsFavorite = rhsConfig && rhsConfig->IsFavorite;

				if (lhsFavorite != rhsFavorite)
				{
					return lhsFavorite;
				}
			}

			int result = compare(lhs, rhs);

			if (result != 0)
			{
				return descending ? result > 0 : result < 0;
			}

			return Core::Str::ToLower(lhs.GetName()) < Core::Str::ToLower(rhs.GetName());
		});
	}
}
