///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  TxLoader.h
/// Description  :  Provides functions to load textures and fetch created textures.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <span>
#include <string>
#include <windows.h>

#include "Engine/Graphics/Renderer/RdrWindowNotify.h"
#include "Engine/Runtime/AdvanceNotify.h"
#include "Services/Resources/PackFile.h"
#include "Services/Async/Clockwork/Dispatcher.h"

#include "Engine/Cleanup/RefCleanerBase.h"
#include "Core/Logging/LogChannel.h"
#include "Services/Networking/HttpClient.h"
#include "TxQueueEntry.h"
#include "TxTexture.h"
#include "Engine/Graphics/Renderer/RdrContext.h"

namespace Raidcore::Engine::Graphics
{
	///----------------------------------------------------------------------------------------------------
	/// CTextureLoader Class
	///----------------------------------------------------------------------------------------------------
	class CTextureLoader : public Core::ILogChannel, public virtual Engine::IRefCleaner, public Engine::IAdvanceNotifyHandler, public IWindowNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Queues requests right away and creates textures on a worker once the device is known.
		/// 	- aGetHttpClient: Returns the uncached shared client for a URL, so shutdown can stop remote downloads.
		///----------------------------------------------------------------------------------------------------
		CTextureLoader(
			RenderContext_t*                                      aRenderCtx,
			std::filesystem::path                                 aOverridesDirectory,
			std::function<Services::CHttpClient*(const std::string&)> aGetHttpClient
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CTextureLoader();

		///----------------------------------------------------------------------------------------------------
		/// Shutdown:
		/// 	Releases all existing textures.
		/// 	TODO: This is just a workaround for ReShade compatibility.
		/// 	In the future either don't have static lifetime for the texloader or release them in another way.
		/// 	Issue: https://github.com/RaidcoreGG/Nexus/issues/138
		///----------------------------------------------------------------------------------------------------
		void Shutdown();

		///----------------------------------------------------------------------------------------------------
		/// OnAdvanceNotify:
		/// 	Dispatches the created textures to their callbacks on the render thread and drops expired
		/// 	entries. Creates the textures here instead if the device is single-threaded.
		///----------------------------------------------------------------------------------------------------
		void OnAdvanceNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Marks the device as known and creates the textures that are ready.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns a Texture_t* with the given identifier or nullptr.
		///----------------------------------------------------------------------------------------------------
		Texture_t* Get(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// GetOrCreate:
		/// 	Returns a Texture_t* with the given identifier or creates it from file path.
		///----------------------------------------------------------------------------------------------------
		Texture_t* GetOrCreate(const char* aIdentifier, const char* aFilename);

		///----------------------------------------------------------------------------------------------------
		/// GetOrCreate:
		/// 	Returns a Texture_t* with the given identifier or creates it from embedded resource.
		/// 	aResourceType is a type name (e.g. "PNG") or a MAKEINTRESOURCE type (e.g. RT_RCDATA).
		///----------------------------------------------------------------------------------------------------
		Texture_t* GetOrCreate(const char* aIdentifier, unsigned aResourceID, LPCSTR aResourceType, HMODULE aModule);

		///----------------------------------------------------------------------------------------------------
		/// GetOrCreate:
		/// 	Returns a Texture_t* with the given identifier or creates it from a Nexus embedded file.
		///----------------------------------------------------------------------------------------------------
		Texture_t* GetOrCreate(const char* aIdentifier, const Services::CPackFile& aPackFile);

		///----------------------------------------------------------------------------------------------------
		/// GetOrCreate:
		/// 	Returns a Texture_t* with the given identifier or creates it from remote URL.
		///----------------------------------------------------------------------------------------------------
		Texture_t* GetOrCreate(const char* aIdentifier, const char* aRemote, const char* aEndpoint);

		///----------------------------------------------------------------------------------------------------
		/// GetOrCreate:
		/// 	Returns a Texture_t* with the given identifier or creates it from memory.
		///----------------------------------------------------------------------------------------------------
		Texture_t* GetOrCreate(const char* aIdentifier, std::span<const uint8_t> aData);

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Requests to load a texture from file and returns to the given callback.
		///----------------------------------------------------------------------------------------------------
		void Load(const char* aIdentifier, const char* aFilename, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing = false);

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Requests to load a texture from an embedded resource and returns to the given callback.
		/// 	aResourceType is a type name (e.g. "PNG") or a MAKEINTRESOURCE type (e.g. RT_RCDATA).
		///----------------------------------------------------------------------------------------------------
		void Load(const char* aIdentifier, unsigned aResourceID, LPCSTR aResourceType, HMODULE aModule, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing = false);

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Requests to load a texture from a Nexus embedded file and returns to the given callback.
		///----------------------------------------------------------------------------------------------------
		void Load(const char* aIdentifier, const Services::CPackFile& aPackFile, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing = false);

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Requests to load a texture from remote URL and returns to the given callback.
		///----------------------------------------------------------------------------------------------------
		void Load(const char* aIdentifier, const char* aRemote, const char* aEndpoint, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing = false);

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Requests to load a texture from memory and returns to the given callback.
		///----------------------------------------------------------------------------------------------------
		void Load(const char* aIdentifier, std::span<const uint8_t> aData, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing = false);

		///----------------------------------------------------------------------------------------------------
		/// GetRegistry:
		/// 	Returns a copy of the registry.
		///----------------------------------------------------------------------------------------------------
		std::map<std::string, Texture_t*> GetRegistry() const;

		///----------------------------------------------------------------------------------------------------
		/// GetQueuedTextures:
		/// 	Returns a copy of all currently queued textures.
		///----------------------------------------------------------------------------------------------------
		std::map<std::string, QueuedTexture_t> GetQueuedTextures() const;

		///----------------------------------------------------------------------------------------------------
		/// CleanupRefs:
		/// 	Removes all TextureReceiver Callbacks that are within the provided address space.
		///----------------------------------------------------------------------------------------------------
		uint32_t CleanupRefs(void* aStartAddress, void* aEndAddress) override;

		private:
		RenderContext_t*                       RenderContext{ nullptr };

		std::filesystem::path                  OverridesDirectory{};

		std::function<Services::CHttpClient*(const std::string&)> GetHttpClient{};

		mutable std::mutex                     Mutex{};
		std::map<std::string, Texture_t*>      Registry{};
		std::map<std::string, QueuedTexture_t> QueuedTextures{};

		Clockwork::Dispatcher<void>            TextureWorker{};
		Clockwork::Dispatcher<void>            CreateWorker{};

		std::atomic<bool>                      IsDeviceReady{ false };
		bool                                   IsFreeThreaded{ true }; /* Written before IsDeviceReady is set. */

		///----------------------------------------------------------------------------------------------------
		/// ProcessRequest:
		/// 	Processes the load request.
		/// 	Returns true if request is already ongoing or fulfilled.
		/// 	Returns false if the load should be cancelled.
		///----------------------------------------------------------------------------------------------------
		bool ProcessRequest(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback, bool aIsShadowing);

		///----------------------------------------------------------------------------------------------------
		/// ShadowTexture:
		/// 	Renames the given identifier, to an alternative name.
		///----------------------------------------------------------------------------------------------------
		void ShadowTexture(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// OverrideTexture:
		/// 	Internal function to override texture load with custom user texture on disk.
		/// 	Returns true if an override exists and queues it.
		///----------------------------------------------------------------------------------------------------
		bool OverrideTexture(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback);

		///----------------------------------------------------------------------------------------------------
		/// IsQueued:
		/// 	Returns a true if the given identifier is already queued.
		///----------------------------------------------------------------------------------------------------
		bool IsQueued(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// Enqueue:
		/// 	Adds an entry to the queue awaiting processing.
		///----------------------------------------------------------------------------------------------------
		void Enqueue(const char* aIdentifier, TEXTURES_RECEIVECALLBACK aCallback);

		///----------------------------------------------------------------------------------------------------
		/// Enqueue:
		/// 	Adds an entry to be downloaded to the queue awaiting processing.
		///----------------------------------------------------------------------------------------------------
		void Enqueue(const char* aIdentifier, std::string aDownloadURL, TEXTURES_RECEIVECALLBACK aCallback);

		///----------------------------------------------------------------------------------------------------
		/// Enqueue:
		/// 	Adds data to a queue entry.
		///----------------------------------------------------------------------------------------------------
		void Enqueue(const char* aIdentifier, unsigned char* aData, int aWidth, int aHeight);

		///----------------------------------------------------------------------------------------------------
		/// QueueDecode:
		/// 	Decodes on a worker into RGBA pixels and queues them, or drops the entry if decoding failed,
		/// 	so the callback runs on the render thread either way.
		///----------------------------------------------------------------------------------------------------
		void QueueDecode(const char* aIdentifier, std::function<unsigned char*(int* aWidth, int* aHeight)> aDecode);

		///----------------------------------------------------------------------------------------------------
		/// Dequeue:
		/// 	Drops a queue entry.
		///----------------------------------------------------------------------------------------------------
		void Dequeue(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// CreateResource:
		/// 	Creates the texture and its view on the device. Only uses the device, never the context, so
		/// 	any thread may call it unless the device is single-threaded. Returns nullptr on failure.
		///----------------------------------------------------------------------------------------------------
		Texture_t* CreateResource(const std::string& aIdentifier, unsigned aWidth, unsigned aHeight, const unsigned char* aData);

		///----------------------------------------------------------------------------------------------------
		/// Complete:
		/// 	Adds a created texture to the registry and marks the entry for dispatch, or invalid if creation
		/// 	failed. Requires the mutex.
		///----------------------------------------------------------------------------------------------------
		void Complete(const std::string& aIdentifier, Texture_t* aTexture);

		///----------------------------------------------------------------------------------------------------
		/// ProcessCreation:
		/// 	Worker function: claims the entries that are ready and creates their textures.
		///----------------------------------------------------------------------------------------------------
		void ProcessCreation(Clockwork::CancellationToken aToken);

		///----------------------------------------------------------------------------------------------------
		/// RequestCreation:
		/// 	Starts the creation worker, if the device is known and free-threaded.
		///----------------------------------------------------------------------------------------------------
		void RequestCreation();

		///----------------------------------------------------------------------------------------------------
		/// DispatchTexture:
		/// 	Dispatches a texture.
		///----------------------------------------------------------------------------------------------------
		void DispatchTexture(const std::string& aIdentifier, Texture_t* aTexture, TEXTURES_RECEIVECALLBACK aCallback);

		///----------------------------------------------------------------------------------------------------
		/// ProcessDownloads:
		/// 	Thread function to process downloads.
		///----------------------------------------------------------------------------------------------------
		void ProcessDownloads(Clockwork::CancellationToken aToken);
	};
}
