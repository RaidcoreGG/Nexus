///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  TextureLoader.cpp
/// Description  :  Provides functions to load textures and fetch created textures.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "TxLoader.h"

#include <d3d11.h>
#include <filesystem>
#include <vector>

#pragma warning(push, 0)
#define STB_IMAGE_IMPLEMENTATION
#include "Services/Encoding/stb/stb_image.h"
#pragma warning(pop)

#include "Services/Async/Clockwork/Dispatcher.h"

#include "Core/Platform/Common/Time.h"
#include "Core/Networking/Url.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"
#include "Core/Platform/Windows/Exe/ExeGuard.h"

namespace Raidcore::Engine::Graphics
{
	CTextureLoader::CTextureLoader(
		RenderContext_t*                                      aRenderCtx,
		std::filesystem::path                                 aOverridesDirectory,
		std::function<Services::CHttpClient*(const std::string&)> aGetHttpClient
	) : Engine::IRefCleaner("TextureLoader"), Core::ILogChannel("Textures")
	{
		assert(aRenderCtx);
		assert(aGetHttpClient);

		this->RenderContext = aRenderCtx;

		this->OverridesDirectory = aOverridesDirectory;
		std::filesystem::create_directories(this->OverridesDirectory);

		this->GetHttpClient = std::move(aGetHttpClient);

		this->TextureWorker = Clockwork::Dispatcher<void>{[this](Clockwork::CancellationToken aToken)
		{
			this->ProcessDownloads(aToken);
		}};
		this->CreateWorker = Clockwork::Dispatcher<void>{[this](Clockwork::CancellationToken aToken)
		{
			this->ProcessCreation(aToken);
		}};

		this->INotifyHandler<Engine::IAdvanceNotifyHandler>::Attach(Engine::ADVANCE_PRIO_TEXTURES);
		this->INotifyHandler<IWindowNotifyHandler>::Attach(WINDOW_PRIO_TEXTURES);
	}

	CTextureLoader::~CTextureLoader()
	{
		this->INotifyHandler<IWindowNotifyHandler>::Detach();
		this->INotifyHandler<Engine::IAdvanceNotifyHandler>::Detach();

		// TODO: Free textures here. Issue: https://github.com/RaidcoreGG/Nexus/issues/138
	}

	void CTextureLoader::Shutdown()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto it = this->Registry.begin(); it != this->Registry.end();)
		{
			/* Release texture. */
			it->second->Resource->Release();

			/* Deallocate wrapper. */
			delete it->second;

			/* Erase entry. */
			it = this->Registry.erase(it);
		}
	}

	void CTextureLoader::OnAdvanceNotify()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		long long now = Core::Time::GetTimestampMs();

		for (auto it = this->QueuedTextures.begin(); it != this->QueuedTextures.end();)
		{
			switch (it->second.Stage)
			{
				default:
				case ETextureStage::None:
				case ETextureStage::Prepare:
				{
					if (now - it->second.Time > 60000)
					{
						this->LogDebug("Dropped texture with ID \"%s\" from queue after %dms at stage %d.", it->first.c_str(), now - it->second.Time, it->second.Stage);
						it->second.Stage = ETextureStage::INVALID;
						++it;
					}
					else
					{
						++it;
					}
					break;
				}
				case ETextureStage::Ready:
				{
					if (this->IsDeviceReady && !this->IsFreeThreaded)
					{
						unsigned char* data = it->second.Data;
						it->second.Data = nullptr;

						Texture_t* texture = this->CreateResource(it->first, it->second.Width, it->second.Height, data);
						stbi_image_free(data);

						this->Complete(it->first, texture);
					}
					++it;
					break;
				}
				case ETextureStage::Creating:
				{
					++it;
					break;
				}
				case ETextureStage::Done:
				case ETextureStage::INVALID:
				{
					if (it->second.Data)
					{
						stbi_image_free(it->second.Data);
						it->second.Data = nullptr;
					}

					if (it->second.Callback)
					{
						this->DispatchTexture(it->first, it->second.Stage == ETextureStage::Done ? it->second.Texture : nullptr, it->second.Callback);
					}

					it = this->QueuedTextures.erase(it);
					break;
				}
			}
		}
	}

	void CTextureLoader::OnWindowNotify()
	{
		if (this->IsDeviceReady || !this->RenderContext->Device)
		{
			return;
		}

		this->IsFreeThreaded = !(this->RenderContext->Device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED);
		this->IsDeviceReady = true;

		this->LogDebug("Device known, creating textures %s.", this->IsFreeThreaded ? "on a worker" : "on the render thread");

		this->RequestCreation();
	}

	Texture_t* CTextureLoader::Get(const char* aIdentifier)
	{
		if (!aIdentifier) { return nullptr; }

		Texture_t* result = nullptr;

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->Registry.find(aIdentifier);

		if (it != this->Registry.end())
		{
			result = it->second;
		}

		return result;
	}

	Texture_t* CTextureLoader::GetOrCreate(const char* aIdentifier, const char* aFilename)
	{
		Texture_t* result = Get(aIdentifier);

		if (!result)
		{
			this->Load(aIdentifier, aFilename, nullptr);
		}

		return result;
	}

	Texture_t* CTextureLoader::GetOrCreate(const char* aIdentifier, unsigned aResourceID, LPCSTR aResourceType, HMODULE aModule)
	{
		Texture_t* result = this->Get(aIdentifier);

		if (!result)
		{
			this->Load(aIdentifier, aResourceID, aResourceType, aModule, nullptr);
		}

		return result;
	}

	Texture_t* CTextureLoader::GetOrCreate(const char* aIdentifier, const Services::CPackFile& aPackFile)
	{
		Texture_t* result = this->Get(aIdentifier);

		if (!result)
		{
			this->Load(aIdentifier, aPackFile, nullptr);
		}

		return result;
	}

	Texture_t* CTextureLoader::GetOrCreate(const char* aIdentifier, const char* aRemote, const char* aEndpoint)
	{
		Texture_t* result = this->Get(aIdentifier);

		if (!result)
		{
			this->Load(aIdentifier, aRemote, aEndpoint, nullptr);
		}

		return result;
	}

	Texture_t* CTextureLoader::GetOrCreate(const char* aIdentifier, std::span<const uint8_t> aData)
	{
		Texture_t* result = this->Get(aIdentifier);

		if (!result)
		{
			this->Load(aIdentifier, aData, nullptr);
		}

		return result;
	}

	void CTextureLoader::Load(const char* aIdentifier, const char* aFilename, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		/* Preprocess the request to determine, if we should load. */
		if (this->ProcessRequest(aIdentifier, aCallback, aIsShadowing))
		{
			return;
		}

		/* Queue the callback. */
		this->Enqueue(aIdentifier, aCallback);

		this->QueueDecode(aIdentifier, [this, identifier = std::string(aIdentifier), filename = std::string(aFilename ? aFilename : "")](int* aWidth, int* aHeight) -> unsigned char*
		{
			if (!std::filesystem::exists(filename))
			{
				this->LogWarning("File provided does not exist: %s (%s)", filename.c_str(), identifier.c_str());
				return nullptr;
			}

			return stbi_load(filename.c_str(), aWidth, aHeight, NULL, 4);
		});
	}

	void CTextureLoader::Load(const char* aIdentifier, unsigned aResourceID, LPCSTR aResourceType, HMODULE aModule, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		/* A null type would make CPackFile look up a Nexus pack type in the addon module. */
		std::span<const uint8_t> data = aResourceType ? Services::CPackFile(aResourceID, aResourceType, aModule).GetBytes() : std::span<const uint8_t>{};

		this->Load(aIdentifier, data, aCallback, aIsShadowing);
	}

	void CTextureLoader::Load(const char* aIdentifier, const Services::CPackFile& aPackFile, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		this->Load(aIdentifier, aPackFile.GetBytes(), aCallback, aIsShadowing);
	}

	void CTextureLoader::Load(const char* aIdentifier, const char* aRemote, const char* aEndpoint, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		/* Preprocess the request to determine, if we should load. */
		if (this->ProcessRequest(aIdentifier, aCallback, aIsShadowing))
		{
			return;
		}

		/* Queue the callback and URL. */
		this->Enqueue(aIdentifier, std::string(aRemote) + std::string(aEndpoint), aCallback);
	}

	void CTextureLoader::Load(const char* aIdentifier, std::span<const uint8_t> aData, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		/* Preprocess the request to determine, if we should load. */
		if (this->ProcessRequest(aIdentifier, aCallback, aIsShadowing))
		{
			return;
		}

		/* Queue the callback. */
		this->Enqueue(aIdentifier, aCallback);

		/* Copied, as the caller's memory is only valid for this call. */
		this->QueueDecode(aIdentifier, [this, identifier = std::string(aIdentifier), bytes = std::vector<uint8_t>(aData.begin(), aData.end())](int* aWidth, int* aHeight) -> unsigned char*
		{
			unsigned char* data = nullptr;

			if (!bytes.empty())
			{
				data = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), aWidth, aHeight, NULL, 4);
			}

			if (!data)
			{
				this->LogDebug("Failed to decode texture from memory (%s)", identifier.c_str());
			}

			return data;
		});
	}

	std::map<std::string, Texture_t*> CTextureLoader::GetRegistry() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		return this->Registry;
	}

	std::map<std::string, QueuedTexture_t> CTextureLoader::GetQueuedTextures() const
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		return this->QueuedTextures;
	}

	uint32_t CTextureLoader::CleanupRefs(void* aStartAddress, void* aEndAddress)
	{
		uint32_t refCounter = 0;

		const std::lock_guard<std::mutex> lock(this->Mutex);

		for (auto& [identifier, qTex] : this->QueuedTextures)
		{
			if (qTex.Callback >= aStartAddress && qTex.Callback <= aEndAddress)
			{
				/* Same as Dequeue() */
				qTex.Stage = ETextureStage::INVALID;
				qTex.Callback = nullptr;

				refCounter++;
			}
		}

		return refCounter;
	}

	bool CTextureLoader::ProcessRequest(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing)
	{
		/* If this is already queued, stop processing. */
		if (this->IsQueued(aIdentifier))
		{
			return true;
		}

		Texture_t* result = this->Get(aIdentifier);

		/* If shadowing any existing texture. */
		if (aIsShadowing)
		{
			/* Reset the result. */
			result = nullptr;

			/* Rename existing texture. */
			this->ShadowTexture(aIdentifier);
		}

		/* We already have a result. Dispatch it and stop processing. */
		if (result)
		{
			this->DispatchTexture(aIdentifier, result, aCallback);
			return true;
		}

		/* Stop processing, if overriding. */
		if (this->OverrideTexture(aIdentifier, aCallback))
		{
			return true;
		}

		return false;
	}

	void CTextureLoader::ShadowTexture(const char* aIdentifier)
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		std::string id = aIdentifier;
		int i = 0;

		auto targetIt = this->Registry.find(id);

		/* Target identifier does not even exist. */
		if (targetIt == this->Registry.end())
		{
			return;
		}

		/* Iterate until free identifier is found. */
		while (auto freeIt = this->Registry.find(id) != this->Registry.end())
		{
			i++;
			id = aIdentifier;
			id.append("_");
			id.append(std::to_string(i));
		}

		/* Move target iterate to free identifier. */
		this->Registry.emplace(id, targetIt->second);
		this->Registry.erase(targetIt);
	}

	bool CTextureLoader::OverrideTexture(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback)
	{
		if (this->OverridesDirectory.empty()) { return false; }

		std::filesystem::path overridepath = this->OverridesDirectory / (aIdentifier + std::string{ ".png" });

		if (std::filesystem::exists(overridepath))
		{
			this->Enqueue(aIdentifier, aCallback);

			this->QueueDecode(aIdentifier, [overridepath](int* aWidth, int* aHeight) -> unsigned char*
			{
				return stbi_load(overridepath.string().c_str(), aWidth, aHeight, NULL, 4);
			});

			/* Signal to stop processing. */
			return true;
		}

		/* Signal to continue processing. */
		return false;
	}

	bool CTextureLoader::IsQueued(const char* aIdentifier)
	{
		if (!aIdentifier) { return false; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->QueuedTextures.find(aIdentifier);

		if (it != this->QueuedTextures.end())
		{
			return true;
		}

		return false;
	}

	void CTextureLoader::Enqueue(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback)
	{
		if (!aIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->QueuedTextures.find(aIdentifier);

		if (it == this->QueuedTextures.end())
		{
			QueuedTexture_t entry{};
			entry.Stage    = ETextureStage::Prepare;
			entry.Data     = nullptr;
			entry.Width    = 0;
			entry.Height   = 0;
			entry.Callback = aCallback;
			entry.Time = Core::Time::GetTimestampMs();

			this->QueuedTextures.emplace(aIdentifier, entry);
		}
	}

	void CTextureLoader::Enqueue(const char* aIdentifier, std::string aDownloadURL, TEXTURES_RECEIVECALLBACK aCallback)
	{
		if (!aIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->QueuedTextures.find(aIdentifier);

		if (it != this->QueuedTextures.end())
		{
			it->second.Stage = ETextureStage::Prepare;
			it->second.DownloadURL = aDownloadURL;
			it->second.Callback = aCallback;
		}
		else
		{
			QueuedTexture_t entry{};
			entry.Stage = ETextureStage::Prepare;
			entry.DownloadURL = aDownloadURL;
			entry.Callback = aCallback;
			entry.Time = Core::Time::GetTimestampMs();

			this->QueuedTextures.emplace(aIdentifier, entry);
			this->TextureWorker();
		}
	}

	void CTextureLoader::Enqueue(const char* aIdentifier, unsigned char* aData, int aWidth, int aHeight)
	{
		if (!aIdentifier) { return; }

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			auto it = this->QueuedTextures.find(aIdentifier);

			if (it != this->QueuedTextures.end())
			{
				it->second.Stage = ETextureStage::Ready;
				it->second.Data   = aData;
				it->second.Width  = aWidth;
				it->second.Height = aHeight;
			}
			else
			{
				QueuedTexture_t entry{};
				entry.Stage = ETextureStage::Ready;
				entry.Data = aData;
				entry.Width = aWidth;
				entry.Height = aHeight;
				entry.Time = Core::Time::GetTimestampMs();

				this->QueuedTextures.emplace(aIdentifier, entry);
			}
		}

		this->RequestCreation();
	}

	void CTextureLoader::QueueDecode(const char* aIdentifier, std::function<unsigned char*(int*, int*)> aDecode)
	{
		Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [this, identifier = std::string(aIdentifier), decode = std::move(aDecode)](Clockwork::CancellationToken aToken)
		{
			int width = 0;
			int height = 0;
			unsigned char* data = decode(&width, &height);

			if (!data)
			{
				/* nullptr response on fail */
				this->Dequeue(identifier.c_str());
				return;
			}

			this->Enqueue(identifier.c_str(), data, width, height);
		});
	}

	void CTextureLoader::Dequeue(const char* aIdentifier)
	{
		if (!aIdentifier) { return; }

		const std::lock_guard<std::mutex> lock(this->Mutex);

		auto it = this->QueuedTextures.find(aIdentifier);

		if (it != this->QueuedTextures.end())
		{
			it->second.Stage = ETextureStage::INVALID;
		}
	}

	Texture_t* CTextureLoader::CreateResource(const std::string& aIdentifier, unsigned aWidth, unsigned aHeight, const unsigned char* aData)
	{
		assert(this->RenderContext->Device && "Texture created before the device is known.");

		if (!aData || aWidth == 0 || aHeight == 0)
		{
			this->LogDebug("No pixel data for texture \"%s\".", aIdentifier.c_str());
			return nullptr;
		}

		/* Create texture description. */
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width            = aWidth;
		desc.Height           = aHeight;
		desc.MipLevels        = 1;
		desc.ArraySize        = 1;
		desc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage            = D3D11_USAGE_DEFAULT;
		desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;
		desc.CPUAccessFlags   = 0;

		/* Create Texture. */
		D3D11_SUBRESOURCE_DATA subResource{};
		subResource.pSysMem          = aData;
		subResource.SysMemPitch      = desc.Width * 4;
		subResource.SysMemSlicePitch = 0;

		ID3D11Texture2D* pTexture = nullptr;
		this->RenderContext->Device->CreateTexture2D(&desc, &subResource, &pTexture);

		if (!pTexture)
		{
			this->LogDebug("CreateTexture2D failed for texture \"%s\".", aIdentifier.c_str());
			return nullptr;
		}

		/* Create SRV. */
		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format                    = DXGI_FORMAT_R8G8B8A8_UNORM;
		srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels       = desc.MipLevels;
		srvDesc.Texture2D.MostDetailedMip = 0;

		ID3D11ShaderResourceView* srv = nullptr;
		this->RenderContext->Device->CreateShaderResourceView(pTexture, &srvDesc, &srv);

		pTexture->Release();

		return new Texture_t{
			aWidth,
			aHeight,
			srv
		};
	}

	void CTextureLoader::Complete(const std::string& aIdentifier, Texture_t* aTexture)
	{
		if (aTexture)
		{
			this->Registry.emplace(aIdentifier, aTexture);
		}

		auto it = this->QueuedTextures.find(aIdentifier);

		/* Dropped or invalidated while it was created: registered, but nothing to dispatch to. */
		if (it == this->QueuedTextures.end() || it->second.Stage == ETextureStage::INVALID)
		{
			return;
		}

		it->second.Texture = aTexture;
		it->second.Stage   = aTexture ? ETextureStage::Done : ETextureStage::INVALID;
	}

	void CTextureLoader::ProcessCreation(Clockwork::CancellationToken aToken)
	{
		struct Claimed_t
		{
			std::string    Identifier;
			unsigned       Width;
			unsigned       Height;
			unsigned char* Data;
		};

		std::vector<Claimed_t> claimed;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			for (auto& [id, qtex] : this->QueuedTextures)
			{
				if (qtex.Stage != ETextureStage::Ready) { continue; }

				/* Claimed, so a parallel run skips it; the data moves here, so the advance never frees it in use. */
				qtex.Stage = ETextureStage::Creating;
				claimed.push_back(Claimed_t{ id, qtex.Width, qtex.Height, qtex.Data });
				qtex.Data = nullptr;
			}
		}

		for (Claimed_t& entry : claimed)
		{
			Texture_t* texture = this->CreateResource(entry.Identifier, entry.Width, entry.Height, entry.Data);
			stbi_image_free(entry.Data);

			const std::lock_guard<std::mutex> lock(this->Mutex);
			this->Complete(entry.Identifier, texture);
		}
	}

	void CTextureLoader::RequestCreation()
	{
		if (!this->IsDeviceReady || !this->IsFreeThreaded) { return; }

		this->CreateWorker();
	}

	void CTextureLoader::DispatchTexture(const std::string& aIdentifier, Texture_t* aTexture, TEXTURES_RECEIVECALLBACK aCallback)
	{
		if (aIdentifier.empty()) { return; }
		if (!aCallback)          { return; }

		PROFILE_SCOPE("Textures/" + Raidcore::Engine::Diagnostics::GetModuleName(aCallback));
		Core::Windows::Fault_t fault{};
		if (!Core::Windows::Guard([&] { aCallback(aIdentifier.c_str(), aTexture); }, &fault))
		{
			this->LogCritical("Texture callback of %s crashed. (%s) %s", Diagnostics::GetModuleName(aCallback).c_str(), aIdentifier.c_str(), Core::Windows::ToString(fault).c_str());
		}
	}

	void CTextureLoader::ProcessDownloads(Clockwork::CancellationToken aToken)
	{
		std::map<std::string, QueuedTexture_t> queueCpy = GetQueuedTextures();

		for (auto& [id, qtex] : queueCpy)
		{
			if (aToken.IsCancelled())
			{
				return;
			}

			std::string downloadUrl = "";

			/* Scope and lock, to verify we're processing this texture on this thread. */
			{
				const std::lock_guard<std::mutex> lock(this->Mutex);
				auto it = this->QueuedTextures.find(id);

				if (it == this->QueuedTextures.end())
				{
					/* Already gone again :( */
					continue;
				}
				else if (it->second.DownloadURL.empty())
				{
					continue;
				}
				else if (it->second.Stage == ETextureStage::Prepare && !it->second.DownloadURL.empty())
				{
					std::swap(downloadUrl, it->second.DownloadURL);
				}
				else
				{
					continue;
				}
			}

			/* If we swapped a download URL, download it. */
			if (!downloadUrl.empty())
			{
				std::string remote = Core::Url::GetBase(qtex.DownloadURL);
				std::string endpoint = Core::Url::GetEndpoint(qtex.DownloadURL);

				Services::HttpResponse_t result = this->GetHttpClient(remote)->Get(endpoint);

				if (!result.Success())
				{
					this->LogDebug("Error fetching %s%s (%s)\nError: %s", remote.c_str(), endpoint.c_str(), id.c_str(), result.Error.c_str());

					/* nullptr response on fail */
					this->Dequeue(id.c_str());

					return;
				}

				// Status is not HTTP_OK
				if (result.StatusCode != 200)
				{
					this->LogDebug("Status %d when fetching %s%s (%s)", result.StatusCode, remote.c_str(), endpoint.c_str(), id.c_str());

					/* nullptr response on fail */
					this->Dequeue(id.c_str());

					return;
				}

				size_t size = result.Content.size();
				unsigned char* remote_data = new unsigned char[size];
				std::memcpy(remote_data, result.Content.data(), size);

				int width = 0;
				int height = 0;
				int components;

				stbi_uc* data = stbi_load_from_memory(remote_data, static_cast<int>(size), &width, &height, &components, 4);

				delete[] remote_data;

				/* Enqueue the data. */
				this->Enqueue(id.c_str(), data, width, height);
				return;
			}
		}
	}
}
