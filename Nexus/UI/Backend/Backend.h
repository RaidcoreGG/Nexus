///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Backend.h
/// Description  :  Contains the ImGui platform and renderer backend of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <d3d11.h>

#include "imgui/imgui.h"

#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Backdrop.h"
#include "UI/Services/Fonts/FontManager.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CUiBackend Class
	/// 	Sets up the ImGui Win32 and DX11 backends on the game's swap chain and draws ImGui frames.
	///----------------------------------------------------------------------------------------------------
	class CUiBackend
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUiBackend(Engine::Graphics::RenderContext_t* aRenderContext, UI::CFontManager* aFontManager);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		/// 	Releases the backends, the render target and the font textures.
		///----------------------------------------------------------------------------------------------------
		~CUiBackend();

		///----------------------------------------------------------------------------------------------------
		/// Initialize:
		/// 	Sets up the backends on the window and device of the render context. Once.
		///----------------------------------------------------------------------------------------------------
		void Initialize();

		///----------------------------------------------------------------------------------------------------
		/// IsInitialized:
		/// 	Returns whether the backends are set up.
		///----------------------------------------------------------------------------------------------------
		bool IsInitialized() const;

		///----------------------------------------------------------------------------------------------------
		/// AcquireRenderTarget:
		/// 	Creates the render target view of the back buffer if there is none. Returns whether there is one.
		///----------------------------------------------------------------------------------------------------
		bool AcquireRenderTarget();

		///----------------------------------------------------------------------------------------------------
		/// ReleaseRenderTarget:
		/// 	Releases the render target view, the only reference to the back buffer. Before the buffers are resized.
		///----------------------------------------------------------------------------------------------------
		void ReleaseRenderTarget();

		///----------------------------------------------------------------------------------------------------
		/// CreateFontDeviceObjects:
		/// 	Uploads the font atlases that are not in io.Fonts. Only while initialized.
		///----------------------------------------------------------------------------------------------------
		void CreateFontDeviceObjects();

		///----------------------------------------------------------------------------------------------------
		/// InvalidateFontTexture:
		/// 	Releases the texture of io.Fonts after its atlas was replaced; the next frame uploads the new one.
		///----------------------------------------------------------------------------------------------------
		void InvalidateFontTexture();

		///----------------------------------------------------------------------------------------------------
		/// NewFrame:
		/// 	Starts a new frame of the backends.
		///----------------------------------------------------------------------------------------------------
		void NewFrame();

		///----------------------------------------------------------------------------------------------------
		/// Draw:
		/// 	Copies the frame for the backdrop and draws the ImGui draw data onto the back buffer.
		///----------------------------------------------------------------------------------------------------
		void Draw(ImDrawData* aDrawData);

		///----------------------------------------------------------------------------------------------------
		/// GetBackdrop:
		/// 	Returns the blurred game frame for translucent windows.
		///----------------------------------------------------------------------------------------------------
		UI::CBackdrop* GetBackdrop();

		private:
		Engine::Graphics::RenderContext_t* RenderContext    = nullptr;
		UI::CFontManager*                  FontManager      = nullptr;
		ID3D11RenderTargetView*            RenderTargetView = nullptr;
		UI::CBackdrop                      Backdrop{};
		bool                               Initialized      = false;
	};
}
