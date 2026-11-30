///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsToolbar.cpp
/// Description  :  Search, filter, sort and category bar and the actions bar of the addons window.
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
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	void CAddonsWindow::RenderFilterBar(ImVec2& aSize)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		/* Sized to last frame's content. A scrollbar would narrow it, rewrap the categories and change
		   the height again, which flickers every frame; without one the width and wrap stay stable. */
		if (ImGui::BeginChild("Filters", aSize, false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
			const EAddonsFilterFlags filter = this->Filter.Get();
			const bool isLibrary = this->Page == EAddonsPage::Library;

			/* Search Term, filling the row up to the buttons after it. */
			float iconBtnWidth = ImGui::GetFrameHeight();
			float trailingWidth = (iconBtnWidth + style.ItemSpacing.x) * (isLibrary ? 1 : 2);

			ImGui::SetNextItemWidth(-trailingWidth);
			if (ImGui::InputTextWithHint("##SearchTerm", Lang::Addons::Search.Text(), this->SearchBuffer.data(), this->SearchBuffer.size()))
			{
				this->SearchTerm = Core::Str::ToLower(this->SearchBuffer.c_str());
				this->Invalidate();
			}

			/* Clear Search Term */
			ImGui::SameLine();
			if (GlyphButton(ICON_FA_XMARK))
			{
				std::fill(this->SearchBuffer.begin(), this->SearchBuffer.end(), '\0');
				this->SearchTerm.clear();
				this->Invalidate();
			}

			/* Installed state filter. The library sorts in the table and filters by the categories below. */
			if (!isLibrary)
			{
				ImGui::SameLine();

				bool isFiltered = (filter & FILTER_INSTALLED) != FILTER_INSTALLED;

				if (GlyphButton(ICON_FA_FILTER, nullptr, isFiltered))
				{
					ImGui::OpenPopup("Filters");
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

			ImGui::Spacing();
			this->RenderSortBar();

			aSize.y = ImGui::GetCursorPos().y;
		}
		ImGui::EndChild();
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

	void CAddonsWindow::RenderActionsBar(ImVec2& aSize)
	{
		GW2::CContext*   ctx    = GW2::CContext::GetContext();
		Engine::CLoader* loader = ctx->GetLoader();

		if (ImGui::BeginChild("Actions", aSize, false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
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

			ImGui::SameLine();

			/* Poll changes */
			if (GlyphButton(ICON_FA_ROTATE))
			{
				loader->NotifyChanges();
			}

			aSize.y = ImGui::GetCursorPos().y;
		}
		ImGui::EndChild();
	}
}
