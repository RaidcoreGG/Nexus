///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrBackdrop.cpp
/// Description  :  Blurred copy of the game frame, drawn behind translucent windows.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "RdrBackdrop.h"

#include <algorithm>
#include <cstring>
#include <d3dcompiler.h>

namespace Raidcore::UI
{
	namespace
	{
		constexpr const char* VertexShaderSource =
			"struct VS_OUTPUT { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };\n"
			"VS_OUTPUT main(uint id : SV_VertexID)\n"
			"{\n"
			"  VS_OUTPUT o;\n"
			"  o.uv = float2((id << 1) & 2, id & 2);\n"
			"  o.pos = float4(o.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
			"  return o;\n"
			"}\n";

		/* 9-tap gaussian folded into 5 bilinear samples. A zero step is a plain bilinear 2x2 downsample. */
		constexpr const char* PixelShaderSource =
			"cbuffer Params : register(b0) { float2 Step; float2 Pad; };\n"
			"Texture2D Source : register(t0);\n"
			"SamplerState Linear : register(s0);\n"
			"float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_Target\n"
			"{\n"
			"  float4 c = Source.Sample(Linear, uv) * 0.2270270270;\n"
			"  c += Source.Sample(Linear, uv + Step * 1.3846153846) * 0.3162162162;\n"
			"  c += Source.Sample(Linear, uv - Step * 1.3846153846) * 0.3162162162;\n"
			"  c += Source.Sample(Linear, uv + Step * 3.2307692308) * 0.0702702703;\n"
			"  c += Source.Sample(Linear, uv - Step * 3.2307692308) * 0.0702702703;\n"
			"  return float4(c.rgb, 1.0);\n"
			"}\n";

		constexpr int BlurIterations = 3;
		constexpr UINT MaxClassInstances = 256;

		template <typename T>
		void SafeRelease(T*& aObject)
		{
			if (aObject)
			{
				aObject->Release();
				aObject = nullptr;
			}
		}

		template <typename T>
		struct ShaderBackup_t
		{
			T*                   Shader                        = nullptr;
			ID3D11ClassInstance* Instances[MaxClassInstances]  = {};
			UINT                 InstanceCount                 = MaxClassInstances;

			void Release()
			{
				SafeRelease(this->Shader);
				for (UINT i = 0; i < this->InstanceCount; i++)
				{
					SafeRelease(this->Instances[i]);
				}
			}
		};

		struct StateBackup_t
		{
			ID3D11RenderTargetView*   RTVs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]                 = {};
			ID3D11DepthStencilView*   DSV                                                         = nullptr;
			D3D11_VIEWPORT            Viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
			UINT                      ViewportCount                                               = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
			ID3D11RasterizerState*    Rasterizer                                                  = nullptr;
			ID3D11BlendState*         Blend                                                       = nullptr;
			float                     BlendFactor[4]                                              = {};
			UINT                      SampleMask                                                  = 0;
			ID3D11DepthStencilState*  DepthStencil                                                = nullptr;
			UINT                      StencilRef                                                  = 0;
			ID3D11ShaderResourceView* PSResource                                                  = nullptr;
			ID3D11SamplerState*       PSSampler                                                   = nullptr;
			ID3D11Buffer*             PSConstants                                                 = nullptr;
			ID3D11InputLayout*        InputLayout                                                 = nullptr;
			D3D11_PRIMITIVE_TOPOLOGY  Topology                                                    = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
			ShaderBackup_t<ID3D11VertexShader>   VS;
			ShaderBackup_t<ID3D11PixelShader>    PS;
			ShaderBackup_t<ID3D11GeometryShader> GS;
			ShaderBackup_t<ID3D11HullShader>     HS;
			ShaderBackup_t<ID3D11DomainShader>   DS;

			void Capture(ID3D11DeviceContext* aCtx)
			{
				aCtx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, this->RTVs, &this->DSV);
				aCtx->RSGetViewports(&this->ViewportCount, this->Viewports);
				aCtx->RSGetState(&this->Rasterizer);
				aCtx->OMGetBlendState(&this->Blend, this->BlendFactor, &this->SampleMask);
				aCtx->OMGetDepthStencilState(&this->DepthStencil, &this->StencilRef);
				aCtx->PSGetShaderResources(0, 1, &this->PSResource);
				aCtx->PSGetSamplers(0, 1, &this->PSSampler);
				aCtx->PSGetConstantBuffers(0, 1, &this->PSConstants);
				aCtx->IAGetInputLayout(&this->InputLayout);
				aCtx->IAGetPrimitiveTopology(&this->Topology);
				aCtx->VSGetShader(&this->VS.Shader, this->VS.Instances, &this->VS.InstanceCount);
				aCtx->PSGetShader(&this->PS.Shader, this->PS.Instances, &this->PS.InstanceCount);
				aCtx->GSGetShader(&this->GS.Shader, this->GS.Instances, &this->GS.InstanceCount);
				aCtx->HSGetShader(&this->HS.Shader, this->HS.Instances, &this->HS.InstanceCount);
				aCtx->DSGetShader(&this->DS.Shader, this->DS.Instances, &this->DS.InstanceCount);
			}

			void Restore(ID3D11DeviceContext* aCtx)
			{
				aCtx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, this->RTVs, this->DSV);
				aCtx->RSSetViewports(this->ViewportCount, this->Viewports);
				aCtx->RSSetState(this->Rasterizer);
				aCtx->OMSetBlendState(this->Blend, this->BlendFactor, this->SampleMask);
				aCtx->OMSetDepthStencilState(this->DepthStencil, this->StencilRef);
				aCtx->PSSetShaderResources(0, 1, &this->PSResource);
				aCtx->PSSetSamplers(0, 1, &this->PSSampler);
				aCtx->PSSetConstantBuffers(0, 1, &this->PSConstants);
				aCtx->IASetInputLayout(this->InputLayout);
				aCtx->IASetPrimitiveTopology(this->Topology);
				aCtx->VSSetShader(this->VS.Shader, this->VS.Instances, this->VS.InstanceCount);
				aCtx->PSSetShader(this->PS.Shader, this->PS.Instances, this->PS.InstanceCount);
				aCtx->GSSetShader(this->GS.Shader, this->GS.Instances, this->GS.InstanceCount);
				aCtx->HSSetShader(this->HS.Shader, this->HS.Instances, this->HS.InstanceCount);
				aCtx->DSSetShader(this->DS.Shader, this->DS.Instances, this->DS.InstanceCount);

				for (ID3D11RenderTargetView*& rtv : this->RTVs) { SafeRelease(rtv); }
				SafeRelease(this->DSV);
				SafeRelease(this->Rasterizer);
				SafeRelease(this->Blend);
				SafeRelease(this->DepthStencil);
				SafeRelease(this->PSResource);
				SafeRelease(this->PSSampler);
				SafeRelease(this->PSConstants);
				SafeRelease(this->InputLayout);
				this->VS.Release();
				this->PS.Release();
				this->GS.Release();
				this->HS.Release();
				this->DS.Release();
			}
		};
	}

	CBackdrop::~CBackdrop()
	{
		this->Release();
	}

	ID3D11ShaderResourceView* CBackdrop::Request()
	{
		this->IsRequested = true;
		return this->HasFailed ? nullptr : this->QuarterA.SRV;
	}

	void CBackdrop::Process(ID3D11Device* aDevice, ID3D11DeviceContext* aDeviceContext, ID3D11RenderTargetView* aBackBuffer)
	{
		this->ReleaseRetired();

		bool isRequested = this->IsRequested;
		this->IsRequested = false;

		if (!isRequested || this->HasFailed || !aDevice || !aDeviceContext || !aBackBuffer)
		{
			return;
		}

		if (!this->VertexShader && !this->CreateShaders(aDevice))
		{
			this->HasFailed = true;
			return;
		}

		ID3D11Resource* resource = nullptr;
		aBackBuffer->GetResource(&resource);
		if (!resource) { return; }

		ID3D11Texture2D* backBuffer = nullptr;
		resource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&backBuffer);
		resource->Release();
		if (!backBuffer) { return; }

		D3D11_TEXTURE2D_DESC desc{};
		backBuffer->GetDesc(&desc);

		if (!this->Copy || desc.Width != this->Width || desc.Height != this->Height || desc.Format != this->Format)
		{
			this->RetireTargets();

			if (!this->CreateTargets(aDevice, desc))
			{
				this->RetireTargets();
				this->HasFailed = true;
				backBuffer->Release();
				return;
			}
		}

		if (desc.SampleDesc.Count > 1)
		{
			aDeviceContext->ResolveSubresource(this->Copy, 0, backBuffer, 0, desc.Format);
		}
		else
		{
			aDeviceContext->CopyResource(this->Copy, backBuffer);
		}

		backBuffer->Release();

		StateBackup_t backup{};
		backup.Capture(aDeviceContext);

		aDeviceContext->IASetInputLayout(nullptr);
		aDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		aDeviceContext->VSSetShader(this->VertexShader, nullptr, 0);
		aDeviceContext->PSSetShader(this->PixelShader, nullptr, 0);
		aDeviceContext->GSSetShader(nullptr, nullptr, 0);
		aDeviceContext->HSSetShader(nullptr, nullptr, 0);
		aDeviceContext->DSSetShader(nullptr, nullptr, 0);
		aDeviceContext->PSSetSamplers(0, 1, &this->Sampler);
		aDeviceContext->PSSetConstantBuffers(0, 1, &this->Constants);
		aDeviceContext->RSSetState(this->Rasterizer);
		aDeviceContext->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
		aDeviceContext->OMSetDepthStencilState(nullptr, 0);

		this->Pass(aDeviceContext, this->CopySRV, this->Half, 0.f, 0.f);
		this->Pass(aDeviceContext, this->Half.SRV, this->QuarterA, 0.f, 0.f);

		for (int i = 1; i <= BlurIterations; i++)
		{
			this->Pass(aDeviceContext, this->QuarterA.SRV, this->QuarterB, i / static_cast<float>(this->QuarterA.Width), 0.f);
			this->Pass(aDeviceContext, this->QuarterB.SRV, this->QuarterA, 0.f, i / static_cast<float>(this->QuarterA.Height));
		}

		ID3D11ShaderResourceView* nullSRV = nullptr;
		aDeviceContext->PSSetShaderResources(0, 1, &nullSRV);

		backup.Restore(aDeviceContext);
	}

	void CBackdrop::Release()
	{
		this->RetireTargets();
		this->ReleaseRetired();

		SafeRelease(this->VertexShader);
		SafeRelease(this->PixelShader);
		SafeRelease(this->Constants);
		SafeRelease(this->Sampler);
		SafeRelease(this->Rasterizer);

		this->IsRequested = false;
		this->HasFailed   = false;
	}

	bool CBackdrop::CreateShaders(ID3D11Device* aDevice)
	{
		ID3DBlob* vsBlob = nullptr;
		ID3DBlob* psBlob = nullptr;

		if (FAILED(D3DCompile(VertexShaderSource, strlen(VertexShaderSource), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, nullptr)))
		{
			return false;
		}

		if (FAILED(D3DCompile(PixelShaderSource, strlen(PixelShaderSource), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, nullptr)))
		{
			vsBlob->Release();
			return false;
		}

		HRESULT vsResult = aDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &this->VertexShader);
		HRESULT psResult = aDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &this->PixelShader);
		vsBlob->Release();
		psBlob->Release();

		D3D11_BUFFER_DESC cbDesc{};
		cbDesc.ByteWidth      = sizeof(float) * 4;
		cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
		cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
		cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		D3D11_SAMPLER_DESC smpDesc{};
		smpDesc.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		smpDesc.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
		smpDesc.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
		smpDesc.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
		smpDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
		smpDesc.MaxLOD         = D3D11_FLOAT32_MAX;

		D3D11_RASTERIZER_DESC rsDesc{};
		rsDesc.FillMode        = D3D11_FILL_SOLID;
		rsDesc.CullMode        = D3D11_CULL_NONE;
		rsDesc.DepthClipEnable = TRUE;

		if (FAILED(vsResult) || FAILED(psResult)
			|| FAILED(aDevice->CreateBuffer(&cbDesc, nullptr, &this->Constants))
			|| FAILED(aDevice->CreateSamplerState(&smpDesc, &this->Sampler))
			|| FAILED(aDevice->CreateRasterizerState(&rsDesc, &this->Rasterizer)))
		{
			SafeRelease(this->VertexShader);
			SafeRelease(this->PixelShader);
			SafeRelease(this->Constants);
			SafeRelease(this->Sampler);
			SafeRelease(this->Rasterizer);
			return false;
		}

		return true;
	}

	bool CBackdrop::CreateTargets(ID3D11Device* aDevice, const D3D11_TEXTURE2D_DESC& aDesc)
	{
		this->Format = aDesc.Format;
		this->Width  = aDesc.Width;
		this->Height = aDesc.Height;

		D3D11_TEXTURE2D_DESC copyDesc{};
		copyDesc.Width            = aDesc.Width;
		copyDesc.Height           = aDesc.Height;
		copyDesc.MipLevels        = 1;
		copyDesc.ArraySize        = 1;
		copyDesc.Format           = aDesc.Format;
		copyDesc.SampleDesc.Count = 1;
		copyDesc.Usage            = D3D11_USAGE_DEFAULT;
		copyDesc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

		if (FAILED(aDevice->CreateTexture2D(&copyDesc, nullptr, &this->Copy))
			|| FAILED(aDevice->CreateShaderResourceView(this->Copy, nullptr, &this->CopySRV)))
		{
			return false;
		}

		UINT halfW    = (std::max)(aDesc.Width / 2, 1u);
		UINT halfH    = (std::max)(aDesc.Height / 2, 1u);
		UINT quarterW = (std::max)(aDesc.Width / 4, 1u);
		UINT quarterH = (std::max)(aDesc.Height / 4, 1u);

		return this->CreateTarget(aDevice, this->Half, halfW, halfH)
			&& this->CreateTarget(aDevice, this->QuarterA, quarterW, quarterH)
			&& this->CreateTarget(aDevice, this->QuarterB, quarterW, quarterH);
	}

	bool CBackdrop::CreateTarget(ID3D11Device* aDevice, Target_t& aTarget, UINT aWidth, UINT aHeight)
	{
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width            = aWidth;
		desc.Height           = aHeight;
		desc.MipLevels        = 1;
		desc.ArraySize        = 1;
		desc.Format           = this->Format;
		desc.SampleDesc.Count = 1;
		desc.Usage            = D3D11_USAGE_DEFAULT;
		desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

		aTarget.Width  = aWidth;
		aTarget.Height = aHeight;

		return SUCCEEDED(aDevice->CreateTexture2D(&desc, nullptr, &aTarget.Texture))
			&& SUCCEEDED(aDevice->CreateRenderTargetView(aTarget.Texture, nullptr, &aTarget.RTV))
			&& SUCCEEDED(aDevice->CreateShaderResourceView(aTarget.Texture, nullptr, &aTarget.SRV));
	}

	void CBackdrop::RetireTargets()
	{
		auto retire = [this](IUnknown* aObject)
		{
			if (aObject) { this->Retired.push_back(aObject); }
		};

		retire(this->Copy);
		retire(this->CopySRV);
		this->Copy    = nullptr;
		this->CopySRV = nullptr;

		for (Target_t* target : { &this->Half, &this->QuarterA, &this->QuarterB })
		{
			retire(target->Texture);
			retire(target->RTV);
			retire(target->SRV);
			*target = {};
		}

		this->Format = DXGI_FORMAT_UNKNOWN;
		this->Width  = 0;
		this->Height = 0;
	}

	void CBackdrop::ReleaseRetired()
	{
		for (IUnknown* object : this->Retired)
		{
			object->Release();
		}

		this->Retired.clear();
	}

	void CBackdrop::Pass(ID3D11DeviceContext* aDeviceContext, ID3D11ShaderResourceView* aSource, const Target_t& aTarget, float aStepX, float aStepY)
	{
		ID3D11ShaderResourceView* nullSRV = nullptr;
		aDeviceContext->PSSetShaderResources(0, 1, &nullSRV);
		aDeviceContext->OMSetRenderTargets(1, &aTarget.RTV, nullptr);

		D3D11_VIEWPORT viewport{};
		viewport.Width    = static_cast<float>(aTarget.Width);
		viewport.Height   = static_cast<float>(aTarget.Height);
		viewport.MaxDepth = 1.f;
		aDeviceContext->RSSetViewports(1, &viewport);

		D3D11_MAPPED_SUBRESOURCE mapped{};
		if (SUCCEEDED(aDeviceContext->Map(this->Constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
		{
			float params[4] = { aStepX, aStepY, 0.f, 0.f };
			memcpy(mapped.pData, params, sizeof(params));
			aDeviceContext->Unmap(this->Constants, 0);
		}

		aDeviceContext->PSSetShaderResources(0, 1, &aSource);
		aDeviceContext->Draw(3, 0);
	}
}
