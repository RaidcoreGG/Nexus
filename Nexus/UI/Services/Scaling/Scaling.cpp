///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiScaling.cpp
/// Description  :  Contains the implementation for UI scaling.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Scaling.h"

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	CScaling::CScaling(Engine::Graphics::RenderContext_t* aRenderCtx)
	{
		this->RenderContext = aRenderCtx;

		this->DpiScalingFactor           = 1.0f;
		this->EffectiveDpiScalingFactor  = 1.0f;
		this->MinResolutionScalingFactor = 1.0f;

		this->UpdateDPI();
		this->UpdateResolution(this->RenderContext->Window.Width, this->RenderContext->Window.Height);

		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Attach(Engine::Graphics::RENDER_PRIO_SCALING);
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Attach(Engine::Graphics::WINDOW_PRIO_SCALING);
	}

	CScaling::~CScaling()
	{
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Detach();
	}

	void CScaling::OnWindowNotify()
	{
		this->UpdateDPI();
		this->UpdateResolution(this->RenderContext->Window.Width, this->RenderContext->Window.Height);
	}

	void CScaling::OnResizeNotify(uint32_t aWidth, uint32_t aHeight)
	{
		this->UpdateResolution(aWidth, aHeight);
	}

	UINT CScaling::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		if (uMsg == WM_DPICHANGED)
		{
			this->UpdateDPI();
		}

		return uMsg;
	}

	void CScaling::UpdateDPI()
	{
		UINT dpi = GetDpiForWindow(this->RenderContext->Window.Handle);

		if (dpi > 0)
		{
			this->DpiScalingFactor = static_cast<float>(dpi) / 96.0f;
		}
		else
		{
			this->DpiScalingFactor = 1.0f;
		}

		if (this->DpiScaling.Get())
		{
			this->EffectiveDpiScalingFactor = this->DpiScalingFactor;
		}
		else
		{
			this->EffectiveDpiScalingFactor = 1.0f;
		}

		ImGuiIO& io = ImGui::GetIO();
		io.FontGlobalScale = this->EffectiveDpiScalingFactor;

		/* DPI was updated, update the cumulative scaling factor. */
		this->UpdateScaling();
	}

	void CScaling::UpdateResolution(UINT aWidth, UINT aHeight)
	{
		/// Takes the window width or 1024, whichever is smaller.
		/// Divides it by 1024, to get a relative scaling factor to that.
		/// Repeats the same with the window height and 768.
		/// Lastly, it takes whichever of these two scaling factors is smaller.
		/// If the window size is >= 1024x768, the scaling factor is 1.
		this->MinResolutionScalingFactor =
			min(
				min(static_cast<float>(aWidth), 1024.0f) / 1024.0f,
				min(static_cast<float>(aHeight), 768.0f) / 768.0f
			);

		this->UpdateScaling();
	}

	float CScaling::GetScale() const
	{
		return this->EffectiveDpiScalingFactor * this->MinResolutionScalingFactor;
	}

	void CScaling::UpdateScaling()
	{
		this->NotifyScalingUpdate(this->GetScale());
	}
}
