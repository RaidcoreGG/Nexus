///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameFonts.cpp
/// Description  :  The Guild Wars 2 fonts, sized to the game's UI scale and published through NexusLink.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "GameFonts.h"

#include <string_view>

#include "imgui/imgui.h"

#include "Engine/DataLink/DlApi.h"
#include "Host/GW2/Addons/API/NexusLink.h"
#include "Host/GW2/Mumble/Link/Mumble.h"
#include "Host/GW2/Mumble/MblConst.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "Resources/Resources.h"
#include "UI/Services/Fonts/FontManager.h"

namespace Raidcore::UI
{
	/* Per UI scale: Font, FontBig, FontUI. The user font merged into each has the same size. */
	static constexpr float s_ScaleFontSizes[4][3] =
	{
		{ 16.0f, 22.0f, 15.0f }, /* Small */
		{ 18.0f, 24.0f, 16.0f }, /* Normal */
		{ 20.0f, 26.0f, 17.5f }, /* Large */
		{ 22.0f, 28.0f, 19.5f }  /* Larger */
	};

	static size_t GetScaleIndex(const Mumble::IdentityV2* aIdentity)
	{
		if (!aIdentity) { return 1; }

		switch (aIdentity->UISize)
		{
			case Mumble::EUIScale::Small:  { return 0; }
			case Mumble::EUIScale::Large:  { return 2; }
			case Mumble::EUIScale::Larger: { return 3; }
			default:                       { return 1; }
		}
	}

	CGameFonts::CGameFonts(Engine::CDataLinkApi* aDataLink, UI::CFontManager* aFontManager)
	{
		this->DataLink    = aDataLink;
		this->FontManager = aFontManager;

		this->INotifyHandler<GW2::IMumbleIdentityNotifyHandler>::Attach(GW2::MUMBLEIDENTITY_PRIO_UI);
		this->INotifyHandler<UI::IFontUpdateNotifyHandler>::Attach();
	}

	CGameFonts::~CGameFonts()
	{
		this->INotifyHandler<UI::IFontUpdateNotifyHandler>::Detach();
		this->INotifyHandler<GW2::IMumbleIdentityNotifyHandler>::Detach();
	}

	void CGameFonts::Load(const std::filesystem::path& aUserFont)
	{
		ImFontConfig config;
		config.MergeMode = true;

		const float* sizes = this->GetSizes();

		this->FontManager->ReplaceFont("MENOMONIA", sizes[0], Resources::FontMenomonia, nullptr);
		if (!aUserFont.empty()) { this->FontManager->ReplaceFont("MENOMONIA_MERGE", sizes[0], aUserFont.string().c_str(), &config); }
		this->FontManager->ReplaceFont("MENOMONIA_BIG", sizes[1], Resources::FontMenomonia, nullptr);
		if (!aUserFont.empty()) { this->FontManager->ReplaceFont("MENOMONIA_BIG_MERGE", sizes[1], aUserFont.string().c_str(), &config); }
		this->FontManager->ReplaceFont("FIRASANS", sizes[2], Resources::FontFiraSans, nullptr);
		if (!aUserFont.empty()) { this->FontManager->ReplaceFont("FIRASANS_MERGE", sizes[2], aUserFont.string().c_str(), &config); }
	}

	void CGameFonts::OnMumbleIdentityNotify(const Mumble::IdentityV2& aIdentity)
	{
		const float* sizes = this->GetSizes();

		this->FontManager->ResizeFont("MENOMONIA",           sizes[0]);
		this->FontManager->ResizeFont("MENOMONIA_MERGE",     sizes[0]);
		this->FontManager->ResizeFont("MENOMONIA_BIG",       sizes[1]);
		this->FontManager->ResizeFont("MENOMONIA_BIG_MERGE", sizes[1]);
		this->FontManager->ResizeFont("FIRASANS",            sizes[2]);
		this->FontManager->ResizeFont("FIRASANS_MERGE",      sizes[2]);
	}

	void CGameFonts::OnFontUpdateNotify(const char* aIdentifier, ImFont* aFont)
	{
		GW2::NexusLinkData_t* nexusLink = static_cast<GW2::NexusLinkData_t*>(this->DataLink->GetResource(GW2::DL_NEXUS_LINK));

		if (!nexusLink) { return; }

		std::string_view id = aIdentifier;

		if (id == "MENOMONIA")          { nexusLink->Font    = aFont; }
		else if (id == "MENOMONIA_BIG") { nexusLink->FontBig = aFont; }
		else if (id == "FIRASANS")      { nexusLink->FontUI  = aFont; }
	}

	const float* CGameFonts::GetSizes() const
	{
		return s_ScaleFontSizes[GetScaleIndex(static_cast<Mumble::IdentityV2*>(this->DataLink->GetResource(GW2::DL_MUMBLE_LINK_IDENTITY_V2)))];
	}
}
