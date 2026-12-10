///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Backend.cpp
/// Description  :  Contains the ImGui platform and renderer backend of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Backend.h"

#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

#include "Core/Logging/LogApi.h"

namespace Raidcore::UI
{
	CUiBackend::CUiBackend(Engine::Graphics::RenderContext_t* aRenderContext, UI::CFontManager* aFontManager)
	{
		this->RenderContext = aRenderContext;
		this->FontManager   = aFontManager;
	}

	void CUiBackend::Initialize()
	{
		if (this->Initialized)
		{
			return;
		}

		if (!(this->RenderContext->Window.Handle && this->RenderContext->Device && this->RenderContext->DeviceContext))
		{
			Core::LogCritical("UI Context", "CUiBackend: the window or the device is not known.");
			return;
		}

		ImGui_ImplWin32_Init(this->RenderContext->Window.Handle);
		ImGui_ImplDX11_Init(this->RenderContext->Device, this->RenderContext->DeviceContext);
		this->FontManager->CreateDeviceObjects(this->RenderContext->Device);

		this->Initialized = true;
	}

	CUiBackend::~CUiBackend()
	{
		if (!this->Initialized)
		{
			return;
		}

		this->ReleaseRenderTarget();

		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();

		this->FontManager->InvalidateDeviceObjects();
	}

	bool CUiBackend::IsInitialized() const
	{
		return this->Initialized;
	}

	bool CUiBackend::AcquireRenderTarget()
	{
		if (!this->Initialized || !this->RenderContext->SwapChain)
		{
			return false;
		}

		if (this->RenderTargetView)
		{
			return true;
		}

		ID3D11Texture2D* backBuffer = nullptr;
		this->RenderContext->SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);

		if (!backBuffer)
		{
			return false;
		}

		this->RenderContext->Device->CreateRenderTargetView(backBuffer, nullptr, &this->RenderTargetView);
		backBuffer->Release();

		return this->RenderTargetView != nullptr;
	}

	void CUiBackend::ReleaseRenderTarget()
	{
		if (this->RenderTargetView)
		{
			this->RenderTargetView->Release();
			this->RenderTargetView = nullptr;
		}
	}

	void CUiBackend::CreateFontDeviceObjects()
	{
		if (!this->Initialized)
		{
			return;
		}

		this->FontManager->CreateDeviceObjects(this->RenderContext->Device);
	}

	void CUiBackend::InvalidateFontTexture()
	{
		if (!this->Initialized)
		{
			return;
		}

		ImGui_ImplDX11_InvalidateDeviceObjects();
	}

	void CUiBackend::NewFrame()
	{
		ImGui_ImplWin32_NewFrame();
		ImGui_ImplDX11_NewFrame();
	}

	void CUiBackend::Draw(ImDrawData* aDrawData)
	{
		this->Backdrop.Process(this->RenderContext->Device, this->RenderContext->DeviceContext, this->RenderTargetView);
		this->RenderContext->DeviceContext->OMSetRenderTargets(1, &this->RenderTargetView, NULL);
		ImGui_ImplDX11_RenderDrawData(aDrawData);
	}

	UI::CBackdrop* CUiBackend::GetBackdrop()
	{
		return &this->Backdrop;
	}
}
