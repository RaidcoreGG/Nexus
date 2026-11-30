///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrBackdrop.h
/// Description  :  Blurred copy of the game frame, drawn behind translucent windows.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <d3d11.h>
#include <vector>

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CBackdrop Class
	///----------------------------------------------------------------------------------------------------
	class CBackdrop
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CBackdrop();

		///----------------------------------------------------------------------------------------------------
		/// Request:
		/// 	Marks the backdrop as used this frame. Returns the blurred frame as an ImTextureID, or nullptr if
		/// 	it is not available. Call while building the frame, before Process.
		///----------------------------------------------------------------------------------------------------
		ID3D11ShaderResourceView* Request();

		///----------------------------------------------------------------------------------------------------
		/// Process:
		/// 	Blurs the current back buffer, if requested this frame. Call before the draw data is rendered.
		///----------------------------------------------------------------------------------------------------
		void Process(ID3D11Device* aDevice, ID3D11DeviceContext* aDeviceContext, ID3D11RenderTargetView* aBackBuffer);

		///----------------------------------------------------------------------------------------------------
		/// Release:
		/// 	Releases all device objects. They are recreated on the next processed frame.
		///----------------------------------------------------------------------------------------------------
		void Release();

		private:
		struct Target_t
		{
			ID3D11Texture2D*          Texture = nullptr;
			ID3D11RenderTargetView*   RTV     = nullptr;
			ID3D11ShaderResourceView* SRV     = nullptr;
			UINT                      Width   = 0;
			UINT                      Height  = 0;
		};

		bool                      IsRequested  = false;
		bool                      HasFailed    = false;

		ID3D11VertexShader*       VertexShader = nullptr;
		ID3D11PixelShader*        PixelShader  = nullptr;
		ID3D11Buffer*             Constants    = nullptr;
		ID3D11SamplerState*       Sampler      = nullptr;
		ID3D11RasterizerState*    Rasterizer   = nullptr;

		DXGI_FORMAT               Format       = DXGI_FORMAT_UNKNOWN;
		UINT                      Width        = 0;
		UINT                      Height       = 0;
		ID3D11Texture2D*          Copy         = nullptr;
		ID3D11ShaderResourceView* CopySRV      = nullptr;
		Target_t                  Half         = {};
		Target_t                  QuarterA     = {};
		Target_t                  QuarterB     = {};

		/* The draw data of the current frame may still reference the previous result. */
		std::vector<IUnknown*>    Retired      = {};

		bool CreateShaders(ID3D11Device* aDevice);
		bool CreateTargets(ID3D11Device* aDevice, const D3D11_TEXTURE2D_DESC& aDesc);
		bool CreateTarget(ID3D11Device* aDevice, Target_t& aTarget, UINT aWidth, UINT aHeight);
		void RetireTargets();
		void ReleaseRetired();
		void Pass(ID3D11DeviceContext* aDeviceContext, ID3D11ShaderResourceView* aSource, const Target_t& aTarget, float aStepX, float aStepY);
	};
}
