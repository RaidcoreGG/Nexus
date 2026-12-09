///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Alerts.cpp
/// Description  :  Contains the logic for the Alerts HUD element.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Alerts.h"

#include <algorithm>

#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"
#include "imgui/ImAnimate/ImAnimate.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	constexpr ImGuiWindowFlags Flags
		= ImGuiWindowFlags_NoDecoration
		| ImGuiWindowFlags_NoInputs
		| ImGuiWindowFlags_NoNav
		| ImGuiWindowFlags_AlwaysAutoResize
		| ImGuiWindowFlags_NoResize
		| ImGuiWindowFlags_NoSavedSettings
		| ImGuiWindowFlags_NoBackground;

	static bool IsSamePart(const AlertPart_t& aLeft, const AlertPart_t& aRight)
	{
		if (aLeft.index() != aRight.index()) { return false; }

		if (const std::string* str = std::get_if<std::string>(&aLeft))
		{
			return *str == std::get<std::string>(aRight);
		}

		return std::get<CText>(aLeft).Key() == std::get<CText>(aRight).Key();
	}

	static bool IsSameMessage(const AlertMessage_t& aLeft, const AlertMessage_t& aRight)
	{
		return std::equal(aLeft.Parts.begin(), aLeft.Parts.end(), aRight.Parts.begin(), aRight.Parts.end(), IsSamePart);
	}

	/* Translating is UI thread only, so queued alerts keep their display strings until they are shown. */
	static std::string GetMessageText(const AlertMessage_t& aAlert)
	{
		std::string text;

		for (const AlertPart_t& part : aAlert.Parts)
		{
			if (const std::string* str = std::get_if<std::string>(&part))
			{
				text.append(*str);
			}
			else
			{
				text.append(std::get<CText>(part).Text());
			}
		}

		return text;
	}

	CAlerts::CAlerts(Engine::CDataLinkApi* aDataLink, Engine::Graphics::RenderContext_t* aRenderContext)
	{
		this->RenderContext = aRenderContext;
		this->NexusLink = (GW2::NexusLinkData_t*)aDataLink->GetResource("DL_NEXUS_LINK");

		this->Engine::INotifyHandler<GW2::IAddonStateNotifyHandler>::Attach(GW2::ADDONSTATE_PRIO_ALERTS);
		this->Engine::INotifyHandler<GW2::IUpdateNotifyHandler>::Attach();
		this->Engine::INotifyHandler<UI::IAlertNotifyHandler>::Attach();
	}

	CAlerts::~CAlerts()
	{
		this->Engine::INotifyHandler<UI::IAlertNotifyHandler>::Detach();
		this->Engine::INotifyHandler<GW2::IUpdateNotifyHandler>::Detach();
		this->Engine::INotifyHandler<GW2::IAddonStateNotifyHandler>::Detach();
	}

	void CAlerts::Render()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->Queue.size() > 0)
		{
			AlertMessage_t& alert   = this->Queue.front();
			std::string     message = GetMessageText(alert);

			ImGui::PushFont((ImFont*)this->NexusLink->FontBig);
			float width = ImGui::CalcTextSize(message.c_str()).x;

			/* center horizontally */
			ImGui::SetNextWindowPos(ImVec2((this->RenderContext->Window.Width - width) / 2.0f, 230.0f * this->NexusLink->Scaling));
			if (ImGui::Begin("##Alerts", (bool*)0, Flags))
			{
				ImColor msgCol;
				switch (alert.Type)
				{
					default:
					case EAlertType::Info:
						msgCol = ImVec4(1.f, 1.f, 0.f, this->Opacity);
						break;
					case EAlertType::Error:
						msgCol = ImVec4(1.f, 0.f, 0.f, this->Opacity);
						break;
				}
				ImGui::TextColoredOutlined(msgCol, "%s", message.c_str());
			}
			ImGui::End();

			ImGui::PopFont();

			if (alert.StartTime == 0)
			{
				alert.StartTime = ImGui::GetCurrentContext()->Time * 1000;
			}
			else if ((ImGui::GetCurrentContext()->Time * 1000 - alert.StartTime) > 5000)
			{
				ImGui::Animate(1, 0, 2500, &this->Opacity, ImAnimate::ECurve::InCubic);
			}
		}

		if (this->Opacity == 0)
		{
			this->Queue.erase(this->Queue.begin());
			this->Opacity = 1;
		}
	}

	void CAlerts::Notify(EAlertType aType, const char* aMessage)
	{
		AlertMessage_t alert{ aType };
		alert.Parts.emplace_back(std::string(aMessage ? aMessage : ""));
		this->Enqueue(std::move(alert));
	}

	void CAlerts::OnAlertNotify(const AlertMessage_t& aAlert)
	{
		AlertMessage_t alert = aAlert;
		this->Enqueue(std::move(alert));
	}

	void CAlerts::OnAddonVolatileDisabled(const std::string& aName)
	{
		if (!this->HasAlertedGameUpdate.exchange(true))
		{
			this->Notify(EAlertType::Info, Lang::Alert::DisabledGameUpdate, "\n", Lang::Alert::DisabledGameUpdateHint);
		}

		this->Notify(EAlertType::Info, aName, " ", Lang::Addons::WasDisabled);
	}

	void CAlerts::OnAddonLoadAfterRestart(const std::string& aName)
	{
		this->Notify(EAlertType::Info, aName, " ", Lang::Addons::LoadAfterRestart);
	}

	void CAlerts::OnAddonUpdatedRestart(const std::string& aName)
	{
		this->Notify(EAlertType::Info, aName, " ", Lang::Addons::UpdatedRestart);
	}

	void CAlerts::OnAddonUpdateAvailable(const std::string& aName)
	{
		this->Notify(EAlertType::Info, aName, ": ", Lang::Library::BadgeUpdate);
	}

	void CAlerts::OnAddonUpdateChecked(const std::string& aName, GW2::EUpdateCheckResult aResult)
	{
		switch (aResult)
		{
			case GW2::EUpdateCheckResult::Failed:
			{
				this->Notify(EAlertType::Error, aName, ": ", Lang::Addons::UpdateCheckFailed);
				break;
			}
			case GW2::EUpdateCheckResult::UpToDate:
			{
				this->Notify(EAlertType::Info, aName, " ", Lang::Addons::UpToDate);
				break;
			}
			case GW2::EUpdateCheckResult::Available:
			{
				this->Notify(EAlertType::Info, aName, ": ", Lang::Library::BadgeUpdate);
				break;
			}
			case GW2::EUpdateCheckResult::Updated:
			{
				this->Notify(EAlertType::Info, aName, " ", Lang::Addons::Updated);
				break;
			}
		}
	}

	void CAlerts::OnSelfUpdated()
	{
		this->Notify(EAlertType::Info, "Nexus ", Lang::Addons::UpdatedRestart);
	}

	void CAlerts::Enqueue(AlertMessage_t&& aAlert)
	{
		if (aAlert.Type == EAlertType::None) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		/* reset fade out if it's the same message */
		if (this->Queue.size() > 0 && IsSameMessage(this->Queue.front(), aAlert))
		{
			this->Opacity = 1.0f;
		}
		else /* otherwise add it to the queue */
		{
			this->Queue.push_back(std::move(aAlert));
		}
	}
}
