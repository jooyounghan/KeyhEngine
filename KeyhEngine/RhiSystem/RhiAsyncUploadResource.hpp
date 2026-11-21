#include "RhiAsyncUploadResource.h"
namespace keyh
{
	template<typename TResource, typename TView>
	RhiAsyncUploadResource<TResource, TView>::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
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
}