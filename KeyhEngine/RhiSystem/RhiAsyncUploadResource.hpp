namespace keyh
{
	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::~RhiAsyncUploadResource()
	{
		if (_resource != nullptr && _uploadTicket.isComplete() == false)
			_uploadManager->waitForUploads();
	}

	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data /*= nullptr*/
	)
	{
		KEYH_STATIC_ASSERT(false, "RhiAsyncUploadResource<TResource, TView> is not specialized for the given resource and view types.");
	}

	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiTextureDesc& textureDesc
		, bool isCubeMap
		, const void* data
		, const Vector<RhiTextureSubresourceData>& subresources
	)
	{
		KEYH_STATIC_ASSERT(false, "RhiAsyncUploadResource<TResource, TView> is not specialized for the given resource and view types.");
	}

	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const uint32 strideInBytes
		, const uint32 offsetInBytes
	)
	{
		KEYH_STATIC_ASSERT(false, "RhiAsyncUploadResource<TResource, TView> is not specialized for the given resource and view types.");
	}

	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const EIndexFormat indexFormat
		, const uint32 offsetInBytes
	)
	{
		KEYH_STATIC_ASSERT(false, "RhiAsyncUploadResource<TResource, TView> is not specialized for the given resource and view types.");
	}

	template<typename TResource, typename TView>
	void RhiAsyncUploadResource<TResource, TView>::update(
		const void* data
		, uint32 sizeInBytes
		, uint32 destinationOffset
	)
	{
		KEYH_STATIC_ASSERT(false, "Only RhiAsyncBindlessBuffer supports buffer updates.");
	}

	template<>
	RhiAsyncBindlessBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
	);
	
	template<>
	RhiAsyncBindlessTexture::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiTextureDesc& textureDesc
		, bool isCubeMap
		, const void* data
		, const Vector<RhiTextureSubresourceData>& subresources
	);

	template<>
	RhiVertexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, uint32 strideInBytes
		, uint32 offsetInBytes
	);

	template<>
	RhiIndexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, EIndexFormat indexFormat
		, uint32 offsetInBytes
	);

	template<>
	void RhiAsyncBindlessBuffer::update(
		const void* data
		, uint32 sizeInBytes
		, uint32 destinationOffset
	);
}
