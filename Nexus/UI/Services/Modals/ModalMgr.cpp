///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ModalMgr.cpp
/// Description  :  Owns and draws the modals of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ModalMgr.h"

namespace Raidcore::UI
{
	CModalMgr::CModalMgr(Engine::Graphics::RenderContext_t* aRenderContext)
		: RenderContext(aRenderContext)
	{
	}

	void CModalMgr::Render()
	{
		ImVec2 center(this->RenderContext->Window.Width * 0.5f, this->RenderContext->Window.Height * 0.5f);

		for (const std::unique_ptr<IModal>& modal : this->Modals)
		{
			modal->Render(center);
		}
	}
}
