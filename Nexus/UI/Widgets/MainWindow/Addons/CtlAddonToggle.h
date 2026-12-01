///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlAddonToggle.h
/// Description  :  Implementation for Load/Unload control.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"

#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Context.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// AddonToggleCtl Namespace
	///----------------------------------------------------------------------------------------------------
	namespace AddonToggleCtl
	{
		///----------------------------------------------------------------------------------------------------
		/// GetButtonText:
		/// 	Returns the text of the toggle state button. E.g. "Load" or "Unload".
		///----------------------------------------------------------------------------------------------------
		inline std::string GetButtonText(GW2::CAddon* aAddon)
		{
			std::string buttonText;
			/* If addon is busy. */
			if (aAddon->IsRunningAction())
			{
				buttonText = aAddon->GetRunningAction() == GW2::EAddonAction::Unload
					? Lang::Addons::Unloading.Text()
					: "...";
			}
			else /* Addon is not busy. */
			{
				if (aAddon->IsLoaded())
				{
					buttonText = Lang::Addons::Unload.Text();
				}
				else
				{
					buttonText = Lang::Addons::Load.Text();
				}

				GW2::Config_t* config = aAddon->GetConfig();

				if (config && aAddon->IsStateLocked() && (config->LastLoadState != aAddon->IsLoaded()))
				{
					buttonText.append("*");
				}
			}

			return buttonText;
		}

		///----------------------------------------------------------------------------------------------------
		/// Toggle:
		/// 	Actually toggles the state of the addon.
		/// 	Returns true, if the user should be prompted instead.
		///----------------------------------------------------------------------------------------------------
		inline bool Toggle(GW2::CAddon* aAddon)
		{
			assert(aAddon->SupportsLoading());

			bool result = false;

			GW2::CContext*   ctx    = GW2::CContext::GetContext();
			GW2::CConfigMgr* cfgmgr = ctx->GetCfgMgr();

			GW2::Config_t* config = aAddon->GetConfig();

			/* If addon is busy. */
			if (aAddon->IsRunningAction())
			{
				/* NOP */
			}
			else /* Addon is not busy. */
			{
				if (aAddon->IsLoaded())
				{
					/* Addon is loaded -> Unload. Saved first, so the addon stays disabled if its Unload crashes. */
					config->LastLoadState = !config->LastLoadState;
					cfgmgr->SaveConfigs();
					aAddon->Unload();
				}
				else
				{
					if (aAddon->IsVersionDisabled())
					{
						/* Addon is not loaded, but was version disabled -> Prompt to load */
						result = true;
					}
					else
					{
						/* Addon is not loaded -> Load */
						aAddon->Load();
						config->LastLoadState = !config->LastLoadState;
						cfgmgr->SaveConfigs();
					}
				}
			}

			return result;
		}

		///----------------------------------------------------------------------------------------------------
		/// Tooltip:
		/// 	Renders a tooltip, if the associated element should have one.
		///----------------------------------------------------------------------------------------------------
		inline void Tooltip(GW2::CAddon* aAddon)
		{
			if (aAddon->IsStateLocked())
			{
				ImGui::TooltipGeneric(Lang::Addons::LockedStateRestart.Text());
			}
		}
	}
}
