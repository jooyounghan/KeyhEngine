#pragma once
#include "RhiEnum.h"
#include "RhiUploadTicket.h"

namespace keyh
{
	class IRhiDevice;
	class RhiUploadManager;
	struct RhiTextureSubresourceData;

	template<typename TResource, typename TView>
	class RhiAsyncUploadResource
	{
	public:
		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiBufferDesc& bufferDesc
			, const void* data
		);

		explicit RhiAsyncUploadResource(
			IRhiDevice* rhiDevice,
			RhiUploadManager* uploadManager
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


	private:
		Ptr<TResource>	_resource;
		Ptr<TView>		_resourceView;
		RhiUploadTicket	_uploadTicket;

	public:
		inline TResource* getResource() const { return _resource.get(); }
		inline TView* getResourceView() const { return _resourceView.get(); }
		inline bool isValid() const { return _uploadTicket.isValid() && _uploadTicket.isComplete(); }
	};

	using RhiAsyncBindlessBuffer = RhiAsyncUploadResource<IRhiBuffer, IRhiBindlessHandle>;
	using RhiAsyncBindlessTexture = RhiAsyncUploadResource<IRhiTexture, IRhiBindlessHandle>;
	using RhiVertexBuffer = RhiAsyncUploadResource<IRhiBuffer, RhiVertexBufferView>;
	using RhiIndexBuffer = RhiAsyncUploadResource<IRhiBuffer, RhiIndexBufferView>;
}
#include "RhiAsyncUploadResource.hpp"



