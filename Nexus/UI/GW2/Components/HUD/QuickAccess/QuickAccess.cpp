///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  QuickAccess.cpp
/// Description  :  Contains the logic for the Quick Access HUD element.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "QuickAccess.h"

#include <algorithm>
#include <utility>

#include "imgui/ImAnimate/ImAnimate.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui/imgui_internal.h"

#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Engine/Loader/Loader.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/GW2/Components/HUD/QuickAccess/QaConst.h"
#include "Resources/Resources.h"
#include "UI/Components/MainWindow/MainWindow.h"
#include "UI/Components/MainWindow/MainWindowBinds.h"
#include "Core/Platform/Common/Time.h"

namespace Raidcore::UI
{
	ImVec2 CQuickAccess::CalcPosition(float aScreenHeight, float aScaling) const
	{
		ImVec2 pos = ImVec2(0.0f, 0.0f);

		switch (this->Location.Get())
		{
			case EQaPosition::Extend: { pos.x = QA_ICON_SIZE * aScaling * GW2_QUICKACCESS_ITEMS; break; }
			case EQaPosition::Under:  { pos.y = QA_ICON_SIZE * aScaling; break; }
			case EQaPosition::Bottom: { pos.y = aScreenHeight - (QA_ICON_SIZE * 2 * aScaling); break; }
			default: break;
		}

		pos.x += this->OffsetX.Get();
		pos.y += this->OffsetY.Get();

		return pos;
	}

	CQuickAccess::CQuickAccess(
		Engine::CDataLinkApi*             aDataLink,
		Engine::Input::CInputBindApi*     aInputBindApi,
		Engine::Graphics::CTextureLoader*  aTextureService,
		Engine::CLoader*                   aLoader,
		Engine::Graphics::RenderContext_t* aRenderContext,
		UI::CLocalization*                 aLocalization,
		UI::CMainWindow*                   aMainWindow
	)
		: Engine::IRefCleaner("Quick Access")
		, Core::ILogChannel("Quick Access")
	{
		this->DataLink       = aDataLink;
		this->InputBindApi   = aInputBindApi;
		this->TextureService = aTextureService;
		this->Loader         = aLoader;
		this->RenderContext  = aRenderContext;
		this->Language       = aLocalization;
		this->MainWindow     = aMainWindow;

		this->NexusLink = (GW2::NexusLinkData_t*)aDataLink->GetResource(GW2::DL_NEXUS_LINK);
		this->MumbleLink = (Mumble::Data*)aDataLink->GetResource(GW2::DL_MUMBLE_LINK);

		/* Preload default icons. */
		this->TextureService->Load(ICON_NEXUS,                 Resources::IconNexus, nullptr);
		this->TextureService->Load(ICON_NEXUS_HOVER,           Resources::IconNexusHover, nullptr);
		this->TextureService->Load(ICON_NEXUS_HALLOWEEN,       Resources::IconNexusHalloween, nullptr);
		this->TextureService->Load(ICON_NEXUS_HALLOWEEN_HOVER, Resources::IconNexusHalloweenHover, nullptr);
		this->TextureService->Load(ICON_NEXUS_XMAS,            Resources::IconNexusXmas, nullptr);
		this->TextureService->Load(ICON_NEXUS_XMAS_HOVER,      Resources::IconNexusXmasHover, nullptr);

		this->IsFestiveDisabled = this->MainWindow->DisableFestiveFlair.Get();
		this->UpdateMenuIcon(this->IsFestiveDisabled);

		this->Attach(GW2::ADDONSTATE_PRIO_QUICKACCESS);
	}

	CQuickAccess::~CQuickAccess()
	{
		this->Detach();

		for (auto& [identifier, shortcut] : this->Registry)
		{
			delete shortcut;
		}
	}

	void CQuickAccess::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		if (aState == GW2::EAddonStateNotify::Loaded || aState == GW2::EAddonStateNotify::Unloaded)
		{
			this->IsStale = true;
		}
	}

	void CQuickAccess::Render()
	{
		/* Before the lock: recreating the menu shortcut takes it. */
		if (this->IsFestiveDisabled != this->MainWindow->DisableFestiveFlair.Get())
		{
			this->IsFestiveDisabled = !this->IsFestiveDisabled;
			this->UpdateMenuIcon(this->IsFestiveDisabled);
		}

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->IsStale.exchange(false))
		{
			this->UpdateNexusLink();
		}

		this->NexusLink->QuickAccessMode = (int)this->Location.Get();
		this->NexusLink->QuickAccessIsVertical = this->VerticalLayout.Get();

		switch (this->Visibility.Get())
		{
			/* continue rendering */
			default:
			case EQaVisibility::AlwaysShow: { break; }

			case EQaVisibility::Gameplay:
			{
				/* don't render if not gameplay */
				if (!this->NexusLink->IsGameplay)
				{
					return;
				}

				break;
			}
			case EQaVisibility::OutOfCombat:
			{
				/* don't render if not gameplay */
				if (!this->NexusLink->IsGameplay)
				{
					return;
				}

				/* don't render if in combat */
				if (this->MumbleLink->Context.IsInCombat)
				{
					return;
				}

				break;
			}
			case EQaVisibility::InCombat:
			{
				/* don't render if not gameplay */
				if (!this->NexusLink->IsGameplay)
				{
					return;
				}

				/* don't render if out of combat */
				if (!this->MumbleLink->Context.IsInCombat)
				{
					return;
				}

				break;
			}

			/* don't render*/
			case EQaVisibility::Hide: { return; }
		}

		uint32_t isActive = 0;

		ImVec2 wndPos = this->CalcPosition(static_cast<float>(this->RenderContext->Window.Height), this->NexusLink->Scaling);

		bool isHoveringNative = false;

		if (this->Location.Get() == EQaPosition::Extend)
		{
			float nativeEnd = QA_ICON_SIZE * this->NexusLink->Scaling * GW2_QUICKACCESS_ITEMS;

			ImVec2 mPos = ImGui::GetMousePos();
			if (mPos.x != -FLT_MAX && mPos.y != -FLT_MAX && mPos.x < nativeEnd - this->OffsetX.Get() && mPos.y < this->NexusLink->Scaling * QA_ICON_SIZE)
			{
				isHoveringNative = true;
			}
		}

		ImGuiWindowFlags flags
			= ImGuiWindowFlags_AlwaysAutoResize
			| ImGuiWindowFlags_NoResize
			| ImGuiWindowFlags_NoCollapse
			| ImGuiWindowFlags_NoBackground
			| ImGuiWindowFlags_NoTitleBar
			| ImGuiWindowFlags_NoSavedSettings;

		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, this->Opacity);

		bool poppedStyles = false;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

		ImGui::SetNextWindowPos(wndPos);
		if (ImGui::Begin("QuickAccess", 0, flags))
		{
			poppedStyles = true;
			ImGui::PopStyleVar(1); // window padding

			for (auto& [identifier, shortcut] : this->Registry)
			{
				isActive += shortcut->Render();

				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(1.f, 1.f) * this->NexusLink->Scaling);
				if (!this->VerticalLayout.Get())
				{
					/* If not vertical (aka is horizontal) force SameLine(). */
					ImGui::SameLine();
				}
				else
				{
					/// If vertical, force SameLine(), then undo it with NewLine().
					/// NewLine() alone or no NewLine() at all unsets with the spacing.
					/// #justimguithings
					ImGui::SameLine();
					ImGui::NewLine();
				}
				ImGui::PopStyleVar(1);
			}

			bool windowHovered = ImGui::IsWindowHovered();
			bool isHovering = windowHovered || isActive || isHoveringNative;

			float opacityMin = 0.5f;
			float opacityMax = 1.0f;

			if (this->OnlyShowOnHover.Get())
			{
				opacityMin = 0.001f;
			}

			if (isHovering)
			{
				ImGui::Animate(opacityMin, opacityMax, 350, &this->Opacity, ImAnimate::ECurve::Linear);
			}
			else
			{
				ImGui::Animate(opacityMax, opacityMin, 350, &this->Opacity, ImAnimate::ECurve::Linear);
			}
		}
		ImGui::End();
		ImGui::PopStyleVar(); // alpha

		if (!poppedStyles)
		{
			ImGui::PopStyleVar(1); // window padding
		}
	}

	void CQuickAccess::AddShortcut(const char* aIdentifier, const char* aTextureIdentifier, const char* aTextureHoverIdentifier, const char* aInputBindIdentifier, const char* aTooltipText)
	{
		if (!aIdentifier)             { return; }
		if (!aTextureIdentifier)      { return; }
		if (!aTextureHoverIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->Registry.find(aIdentifier) == this->Registry.end())
		{
			CShortcutIcon* shortcut = new CShortcutIcon(
				aIdentifier,
				aTextureIdentifier,
				aTextureHoverIdentifier,
				aInputBindIdentifier ? aInputBindIdentifier : "",
				aTooltipText ? aTooltipText : "",
				this->InputBindApi,
				this->TextureService,
				this->Loader,
				this->DataLink,
				this->Language
			);

			/* If the current shortcut ID is in the suppressed list. */
			const std::vector<std::string> suppressed = this->SuppressedShortcuts.Get();
			bool isSuppressed = std::find(suppressed.begin(), suppressed.end(), aIdentifier) != suppressed.end();

			shortcut->SetSuppression(isSuppressed);

			auto notifIt = this->OrphanedNotifications.find(aIdentifier);

			if (notifIt != this->OrphanedNotifications.end())
			{
				for (const std::string& key : notifIt->second)
				{
					shortcut->PushNotifcationSafe(key);
				}

				this->OrphanedNotifications.erase(notifIt);
			}

			this->Registry.emplace(aIdentifier, shortcut);
		}

		/* Check if this shortcut can maybe adopt some orphans. */
		this->WhereAreMyParents();
		this->IsStale = true;
	}

	void CQuickAccess::RemoveShortcut(const char* aIdentifier)
	{
		if (!aIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->Registry.find(aIdentifier);

		if (it != this->Registry.end())
		{
			for (auto& [identifier, ctxitem] : it->second->TakeContextMenuItems())
			{
				auto orphanIt = this->OrphanedCallbacks.find(identifier);

				if (orphanIt == this->OrphanedCallbacks.end())
				{
					this->OrphanedCallbacks.emplace(identifier, ctxitem);
				}
			}

			std::vector<std::string> notifications = it->second->TakeNotificationKeys();

			if (!notifications.empty())
			{
				this->OrphanedNotifications.emplace(aIdentifier, std::move(notifications));
			}

			delete it->second;
			this->Registry.erase(it);
		}

		this->IsStale = true;
	}

	void CQuickAccess::PushNotification(const char* aIdentifier, const char* aNotificationKey)
	{
		if (!aIdentifier)      { return; }
		if (!aNotificationKey) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->Registry.find(aIdentifier);

		if (it != this->Registry.end())
		{
			it->second->PushNotifcationSafe(aNotificationKey);
		}
	}

	void CQuickAccess::PopNotification(const char* aIdentifier, const char* aNotificationKey)
	{
		if (!aIdentifier)      { return; }
		if (!aNotificationKey) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->Registry.find(aIdentifier);

		if (it != this->Registry.end())
		{
			it->second->PopNotifcationSafe(aNotificationKey);
			return;
		}

		auto orphanIt = this->OrphanedNotifications.find(aIdentifier);

		if (orphanIt != this->OrphanedNotifications.end())
		{
			std::vector<std::string>& keys = orphanIt->second;
			keys.erase(std::remove(keys.begin(), keys.end(), aNotificationKey), keys.end());
		}
	}

	void CQuickAccess::AddContextItem(const char* aIdentifier, UI::GUI_RENDER aShortcutRenderCallback)
	{
		this->AddContextItem(aIdentifier, QA_MENU, aShortcutRenderCallback);
	}

	void CQuickAccess::AddContextItem(const char* aIdentifier, const char* aTargetShortcutIdentifier, UI::GUI_RENDER aShortcutRenderCallback)
	{
		if (!aIdentifier)               { return; }
		if (!aTargetShortcutIdentifier) { return; }
		if (!aShortcutRenderCallback)   { return; }

		ContextItem_t contextItem{
			aTargetShortcutIdentifier,
			aShortcutRenderCallback
		};

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto parentIt = this->Registry.find(aTargetShortcutIdentifier);

		if (parentIt != this->Registry.end())
		{
			parentIt->second->AddContextItem(aIdentifier, contextItem);
		}
		else
		{
			auto orphanIt = this->OrphanedCallbacks.find(aIdentifier);

			if (orphanIt == this->OrphanedCallbacks.end())
			{

				this->OrphanedCallbacks.emplace(aIdentifier, contextItem);
			}
			else
			{
				this->LogWarning(
					"Context menu item already registered: %s (Parent: \"%s\")",
					aIdentifier,
					aTargetShortcutIdentifier
				);
			}
		}

		this->IsStale = true;
	}

	void CQuickAccess::RemoveContextItem(const char* aIdentifier)
	{
		if (!aIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto& [identifier, shortcut] : this->Registry)
		{
			shortcut->RemoveContextItem(aIdentifier);
		}

		this->OrphanedCallbacks.erase(aIdentifier);

		this->IsStale = true;
	}

	std::vector<std::string> CQuickAccess::GetShortcutIdentifiers() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		std::vector<std::string> identifiers;
		identifiers.reserve(this->Registry.size());

		for (const auto& [identifier, shortcut] : this->Registry)
		{
			identifiers.push_back(identifier);
		}

		return identifiers;
	}

	uint32_t CQuickAccess::CleanupRefs(void* aStartAddress, void* aEndAddress)
	{
		uint32_t refCounter = 0;

		const std::lock_guard<std::mutex> lock(this->Mutex);

		/* Remove bastard children. */
		for (auto orphanIt = this->OrphanedCallbacks.begin(); orphanIt != this->OrphanedCallbacks.end();)
		{
			UI::GUI_RENDER callback = orphanIt->second.Callback;
			if (callback >= aStartAddress && callback <= aEndAddress)
			{
				refCounter++;
				orphanIt = this->OrphanedCallbacks.erase(orphanIt);
			}
			else
			{
				orphanIt++;
			}
		}

		/* Cleanup references for shortcuts. They must not inherit IRefCleaner because of this deadlocking. */
		for (auto& [identifier, shortcut] : this->Registry)
		{
			refCounter += shortcut->CleanupRefs(aStartAddress, aEndAddress);
		}

		this->IsStale = true;

		return refCounter;
	}

	void CQuickAccess::WhereAreMyParents()
	{
		for (auto orphanIt = this->OrphanedCallbacks.begin(); orphanIt != this->OrphanedCallbacks.end();)
		{
			/* Check if a shortcut exists, that matches the orphan's target. */
			auto parentIt = this->Registry.find(orphanIt->second.ParentID);

			/* If we do have a parent. */
			if (parentIt != this->Registry.end())
			{
				parentIt->second->AddContextItem(orphanIt->first, orphanIt->second);

				/* Annihilate the orphan. */
				orphanIt = this->OrphanedCallbacks.erase(orphanIt);
			}
			else
			{
				/* Still an orphan :( */
				orphanIt++;
			}
		}
	}

	void CQuickAccess::UpdateMenuIcon(bool aDisableFestiveFlair)
	{
		/* Remove existing shortcut. */
		this->RemoveShortcut(QA_MENU);

		const char* icon      = ICON_NEXUS;
		const char* iconHover = ICON_NEXUS_HOVER;

		if (!aDisableFestiveFlair)
		{
			switch (Core::Time::GetMonth())
			{
				case 10:
				{
					icon = ICON_NEXUS_HALLOWEEN;
					iconHover = ICON_NEXUS_HALLOWEEN_HOVER;
					break;
				}
				case 12:
				{
					icon = ICON_NEXUS_XMAS;
					iconHover = ICON_NEXUS_XMAS_HOVER;
					break;
				}
			}
		}

		/* Recreate shortcut with appropriate icon. */
		this->AddShortcut(QA_MENU, icon, iconHover, UI::KB_MENU, Lang::QuickAccess::NexusMenu.Key());
	}

	void CQuickAccess::ApplySuppression(const std::vector<std::string>& aSuppressedShortcuts)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto& [id, shortcut] : this->Registry)
		{
			/* If the current shortcut ID is in the suppressed list. */
			bool isSuppressed = std::find(aSuppressedShortcuts.begin(), aSuppressedShortcuts.end(), id) != aSuppressedShortcuts.end();

			shortcut->SetSuppression(isSuppressed);
		}
	}

	void CQuickAccess::UpdateNexusLink()
	{
		int amtValid = 0;

		for (auto& [identifier, shortcut] : this->Registry)
		{
			if (shortcut->IsActive())
			{
				amtValid++;
			}
		}

		this->NexusLink->QuickAccessIconsCount = amtValid;
	}
}
