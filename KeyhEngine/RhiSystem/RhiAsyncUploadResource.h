#pragma once
#include "RhiEnum.h"
#include "RhiUploadManager.h"

namespace keyh
{
	class IRhiDevice;
	class RhiUploadManager;
	class IRhiTexture;
	class IRhiBindlessHandle;
	struct RhiBufferDesc;
	struct RhiTextureDesc;
	struct RhiTextureSubresourceData;

	template<typename TResource, typename TView>
	class RhiAsyncUploadResource
	{
	public:
		RhiAsyncUploadResource() = default;
		~RhiAsyncUploadResource();

	public:
		RhiAsyncUploadResource(const RhiAsyncUploadResource&) = delete;
		RhiAsyncUploadResource& operator=(const RhiAsyncUploadResource&) = delete;

	public:
		RhiAsyncUploadResource(RhiAsyncUploadResource&&) = default;
		RhiAsyncUploadResource& operator=(RhiAsyncUploadResource&&) = default;

	public:
		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiBufferDesc& bufferDesc
			, const void* data = nullptr
		);

		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiTextureDesc& textureDesc
			, bool isCubeMap
			, const void* data
			, const Vector<RhiTextureSubresourceData>& subresources
		);

		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiBufferDesc& bufferDesc
			, const void* data
			, const uint32 strideInBytes
			, const uint32 offsetInBytes = 0
		);

		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiBufferDesc& bufferDesc
			, const void* data
			, const EIndexFormat indexFormat
			, const uint32 offsetInBytes = 0
		);

	public:
		void update(const void* data, uint32 sizeInBytes, uint32 destinationOffset = 0);

	private:
		Ptr<TResource>	_resource;
		Ptr<TView>		_resourceView;
		RhiUploadTicket	_uploadTicket;

	private:
		RhiUploadManager* _uploadManager = nullptr;

	public:
		inline TResource* getResource() const { return _resource.get(); }
		inline TView* getResourceView() const { return _resourceView.get(); }
		inline bool isValid() const { return _resource != nullptr && _resourceView != nullptr && _uploadTicket.isComplete(); }
	};

	using RhiAsyncBindlessBuffer = RhiAsyncUploadResource<IRhiBuffer, IRhiBindlessHandle>;
	using RhiAsyncBindlessTexture = RhiAsyncUploadResource<IRhiTexture, IRhiBindlessHandle>;
	using RhiVertexBuffer = RhiAsyncUploadResource<IRhiBuffer, RhiVertexBufferView>;
	using RhiIndexBuffer = RhiAsyncUploadResource<IRhiBuffer, RhiIndexBufferView>;
}
#include "RhiAsyncUploadResource.hpp"
