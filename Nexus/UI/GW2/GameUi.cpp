///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameUi.cpp
/// Description  :  Composes the Guild Wars 2 user interface from the UI context.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "GameUi.h"

#include <memory>

#include "UI/GW2/Components/HUD/Alerts/Alerts.h"
#include "UI/GW2/Components/HUD/QuickAccess/QuickAccess.h"
#include "UI/Components/MainWindow/MainWindow.h"
#include "UI/Components/MainWindow/Pages/About/About.h"
#include "UI/Components/MainWindow/Pages/Addons/Addons.h"
#include "Core/Platform/Common/CmdLine.h"
#include "UI/Components/MainWindow/Pages/Binds/Binds.h"
#include "UI/Components/MainWindow/Pages/Debug/Debug.h"
#include "UI/Components/MainWindow/Pages/Log/Log.h"
#include "UI/Components/MainWindow/Pages/Options/Options.h"
#include "UI/Components/Modals/BindSetterModal.h"
#include "UI/Components/Modals/ExportStyleModal.h"
#include "UI/Components/Modals/ImportStyleModal.h"
#include "UI/Components/Modals/InstallConfirmationModal.h"
#include "UI/Components/Modals/LoadConfirmationModal.h"
#include "UI/Components/Modals/UninstallConfirmationModal.h"
#include "UI/GW2/Components/HUD/MumbleInspector/MumbleInspector.h"
#include "UI/GW2/Components/MainWindow/Pages/Binds/GameBinds.h"
#include "UI/GW2/Components/MainWindow/Pages/Options/OptGame.h"
#include "UI/GW2/Services/Fonts/GameFonts.h"

namespace Raidcore::GW2
{
	CGameUi::CGameUi(
		const Core::Version_t&             aVersion,
		const char*                        aBuild,
		Engine::Graphics::RenderContext_t* aRenderContext,
		Engine::Graphics::CTextureLoader*  aTextureService,
		Engine::CDataLinkApi*              aDataLink,
		Engine::Input::CInputBindApi*      aInputBindApi,
		Engine::CLoader*                   aLoader,
		GW2::CConfigMgr*                   aConfigMgr,
		GW2::CLibraryMgr*                  aLibrary,
		GW2::ArcDPS::CArcApi*              aArcApi,
		GW2::CGameBindsApi*                aGameBindsApi,
		GW2::CMouseResetFix*               aMouseResetFix,
		GW2::CUpdater*                     aSelfUpdater,
		const std::filesystem::path&       aGameBindsDirectory,
		UI::CUiContext*                    aUiContext,
		Engine::Diagnostics::CProfiler*    aProfiler
	)
		: Scaling(aDataLink, aUiContext->GetScaling())
	{
		UI::CModalMgr*     modals     = aUiContext->GetModals();
		UI::CComponentMgr* components = aUiContext->GetComponents();
		UI::CLocalization* language   = aUiContext->GetLocalization();
		UI::CFontManager*  fonts      = aUiContext->GetFontManager();

		aUiContext->AddFontSet<UI::CGameFonts>(aDataLink, fonts);

		UI::AddonsModals_t addonsModals{};
		UI::CBindSetterModal* bindSetter = modals->Add<UI::CBindSetterModal>(aInputBindApi, language);
		addonsModals.BindSetter = bindSetter;
		addonsModals.Install    = modals->Add<UI::CInstallConfirmationModal>(aLibrary);
		addonsModals.Load       = modals->Add<UI::CLoadConfirmationModal>(aLoader, aConfigMgr);
		addonsModals.Uninstall  = modals->Add<UI::CUninstallConfirmationModal>(aLoader);

		UI::CExportStyleModal* exportStyle = modals->Add<UI::CExportStyleModal>(aUiContext->GetStyle()->GetDirectory());
		UI::CImportStyleModal* importStyle = modals->Add<UI::CImportStyleModal>(aUiContext->GetStyle());

		this->Alerts      = components->Add<UI::CAlerts>(aDataLink, aRenderContext);
		components->Add<UI::CMumbleOverlay>(aDataLink, aInputBindApi);
		UI::CMainWindow* mainWindow = components->Add<UI::CMainWindow>(aVersion, aInputBindApi, aTextureService, aSelfUpdater, aConfigMgr, fonts, aUiContext->GetBackdrop());
		this->QuickAccess = components->Add<UI::CQuickAccess>(aDataLink, aInputBindApi, aTextureService, aLoader, aRenderContext, language, mainWindow);

		mainWindow->SetPage(UI::EPage::Addons,  std::make_unique<UI::CAddonsPage>(UI::EAddonsPage::Installed, aLoader, aLibrary, aArcApi, aConfigMgr, aUiContext->GetBinds(), addonsModals, language, aUiContext->GetRenderMgr(), fonts, aProfiler));
		mainWindow->SetPage(UI::EPage::Library, std::make_unique<UI::CAddonsPage>(UI::EAddonsPage::Library,   aLoader, aLibrary, aArcApi, aConfigMgr, aUiContext->GetBinds(), addonsModals, language, aUiContext->GetRenderMgr(), fonts, aProfiler));
		std::unique_ptr<UI::COptionsPage> options = std::make_unique<UI::COptionsPage>(aSelfUpdater, aUiContext, mainWindow, language, aUiContext->GetScaling(), aUiContext->GetInput(), aUiContext->GetEscapeClosingService(), fonts, aUiContext->GetStyle(), exportStyle, importStyle);
		options->AddSection(std::make_unique<UI::COptGameSection>(aRenderContext, aMouseResetFix, this->QuickAccess));
		mainWindow->SetPage(UI::EPage::Options, std::move(options));

		std::unique_ptr<UI::CBindsPage> binds = std::make_unique<UI::CBindsPage>(aInputBindApi, aUiContext->GetBinds(), language, bindSetter);
		binds->AddSection(std::make_unique<UI::CGameBindsSection>(aGameBindsApi, language, bindSetter, aGameBindsDirectory));
		mainWindow->SetPage(UI::EPage::Binds, std::move(binds));
		mainWindow->SetPage(UI::EPage::Log,     std::make_unique<UI::CLogPage>());

		if (Core::CmdLine::HasArgument("-ggdev"))
		{
			mainWindow->SetPage(UI::EPage::Debug, std::make_unique<UI::CDebugPage>(aProfiler, aLoader));
		}

		mainWindow->SetPage(UI::EPage::About,   std::make_unique<UI::CAboutPage>(aVersion, aBuild, aTextureService, aSelfUpdater, fonts));

		/* Not drawn until the license is accepted, so it opens right after. */
		if (!aUiContext->IsLicenseAccepted())
		{
			mainWindow->Activate();
		}
	}

	UI::CAlerts* CGameUi::GetAlerts()
	{
		return this->Alerts;
	}

	UI::CQuickAccess* CGameUi::GetQuickAccess()
	{
		return this->QuickAccess;
	}
}
