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
		/// IsEnabled:
		/// 	Returns true, if the button should offer to unload.
		/// 	State-locked addons cannot change until restart, so they reflect the next-launch state instead.
		///----------------------------------------------------------------------------------------------------
		inline bool IsEnabled(GW2::CAddon* aAddon)
		{
			GW2::Config_t* config = aAddon->GetConfig();

			if (config && aAddon->IsStateLocked())
			{
				return config->LastLoadState;
			}

			return aAddon->IsLoaded();
		}

		///----------------------------------------------------------------------------------------------------
		/// IsPendingRestart:
		/// 	Returns true, if a state-locked addon will load or unload the next time the game starts.
		///----------------------------------------------------------------------------------------------------
		inline bool IsPendingRestart(GW2::CAddon* aAddon)
		{
			GW2::Config_t* config = aAddon->GetConfig();

			return config && aAddon->IsStateLocked() && config->LastLoadState != aAddon->IsLoaded();
		}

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
			else if (IsPendingRestart(aAddon))
			{
				buttonText = IsEnabled(aAddon)
					? Lang::Addons::LoadDeferred.Text()
					: Lang::Addons::DisableDeferred.Text();
			}
			else
			{
				buttonText = IsEnabled(aAddon)
					? Lang::Addons::Unload.Text()
					: Lang::Addons::Load.Text();
			}

			return buttonText;
		}

		///----------------------------------------------------------------------------------------------------
		/// Toggle:
		/// 	Loads or unloads the addon, as offered by the button, and persists that as its next-launch state.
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
				if (IsEnabled(aAddon))
				{
					/* Saved first, so the addon stays disabled if its Unload crashes. */
					if (config)
					{
						config->LastLoadState = false;
						cfgmgr->SaveConfigs();
					}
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
						if (config)
						{
							config->LastLoadState = true;
							cfgmgr->SaveConfigs();
						}
						aAddon->Load();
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
			if (IsPendingRestart(aAddon))
			{
				ImGui::TooltipGeneric("%s", IsEnabled(aAddon)
					? Lang::Addons::LoadDeferredHint.Text()
					: Lang::Addons::DisableDeferredHint.Text());
			}
			else if (aAddon->IsStateLocked())
			{
				ImGui::TooltipGeneric("%s", Lang::Addons::LockedStateRestart.Text());
			}
		}
	}
}
