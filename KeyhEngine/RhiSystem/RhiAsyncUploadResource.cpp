#include "RhiSystemPch.h"
#include "RhiAsyncUploadResource.h"
#include "RhiEnum.h"
#include "IRhiDevice.h"
#include "RhiUploadManager.h"

namespace keyh
{
	RhiAsyncBindlessBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
	)
	{
		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		_resourceView = rhiDevice->createBufferBindlessHandle(_resource.get());		
		_uploadTicket = uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	RhiAsyncBindlessTexture::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiTextureDesc& textureDesc
		, bool isCubeMap
		, const void* data
		, const Vector<RhiTextureSubresourceData>& subresources
	)
	{
		_resource = rhiDevice->createTexture(textureDesc);
		_resourceView = rhiDevice->createTextureBindlessHandle(_resource.get(), isCubeMap);
		_uploadTicket = uploadManager->requestTextureUpload(
			_resource.get()
			, data
			, subresources
		);
	}

	RhiVertexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const uint32 strideInBytes
		, const uint32 offsetInBytes /*= 0*/
	)
	{
		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

		_resourceView = makePtr<RhiVertexBufferView>();
		_resourceView->_buffer = _resource.get();
		_resourceView->_offsetInBytes = offsetInBytes;
		_resourceView->_sizeInBytes = bufferDesc._width;
		_resourceView->_strideInBytes = strideInBytes;

		_uploadTicket = uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	RhiIndexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const EIndexFormat indexFormat
		, const uint32 offsetInBytes /*= 0*/
	)
	{
		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

		_resourceView = makePtr<RhiIndexBufferView>();
		_resourceView->_buffer = _resource.get();
		_resourceView->_offsetInBytes = offsetInBytes;
		_resourceView->_sizeInBytes = bufferDesc._width;
		_resourceView->_format = indexFormat;

		_uploadTicket = uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}
}