#include "RhiSystemPch.h"
#include "RhiAsyncUploadResource.h"
#include "IRhiBuffer.h"
#include "IRhiTexture.h"
#include "IRhiBindlessHandle.h"
#include "IRhiDevice.h"
#include "RhiUploadManager.h"

namespace keyh
{
	RhiAsyncBuffer::RhiAsyncBuffer(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
	)
		: _uploadManager(uploadManager)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Async buffer creation requires an RHI device.");
		KEYH_ASSERT(_uploadManager != nullptr, "Async buffer creation requires an upload manager.");
		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		if (_resource == nullptr)
			return;
		if (data == nullptr)
			return;

		_uploadTicket = uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	RhiAsyncBuffer::~RhiAsyncBuffer()
	{
		if (_resource != nullptr && _uploadTicket.isComplete() == false)
			_uploadManager->waitForUploads();
	}

	void RhiAsyncBuffer::update(
		const void* data
		, uint32 sizeInBytes
		, uint32 destinationOffset
	)
	{
		if (_resource == nullptr)
		{
			KEYH_ASSERT(false, "Initialize the buffer successfully before requesting an update.");
			return;
		}

		_uploadTicket = _uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, sizeInBytes
			, destinationOffset
		);
	}



	template<>
	RhiAsyncBindlessBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data /*= nullptr*/
	)
		: _uploadManager(uploadManager)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Async resource creation requires an RHI device.");
		KEYH_ASSERT(_uploadManager != nullptr, "Async resource creation requires an upload manager.");

		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		if (_resource == nullptr)
			return;
		_resourceView = rhiDevice->createBufferBindlessHandle(_resource.get());
		if (_resourceView == nullptr || _resourceView->getBindlessDescriptorIndex() == kInvalidUint32)
		{
			_resourceView = nullptr;
			_resource = nullptr;
			return;
		}

		if (data == nullptr)
			return;

		_uploadTicket = _uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	template<>
	RhiAsyncBindlessTexture::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiTextureDesc& textureDesc
		, bool isCubeMap
		, const void* data
		, const Vector<RhiTextureSubresourceData>& subresources
	)
		: _uploadManager(uploadManager)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Async resource creation requires an RHI device.");
		KEYH_ASSERT(_uploadManager != nullptr, "Async resource creation requires an upload manager.");
		if (data == nullptr)
		{
			KEYH_ASSERT(false, "Async texture and vertex/index buffer creation requires source data.");
			return;
		}

		_resource = rhiDevice->createTexture(textureDesc);
		if (_resource == nullptr)
			return;
		_resourceView = rhiDevice->createTextureBindlessHandle(_resource.get(), isCubeMap);
		if (_resourceView == nullptr || _resourceView->getBindlessDescriptorIndex() == kInvalidUint32)
		{
			_resourceView = nullptr;
			_resource = nullptr;
			return;
		}
		_uploadTicket = _uploadManager->requestTextureUpload(
			_resource.get()
			, data
			, subresources
		);
		if (_uploadTicket.isValid() == false)
		{
			_resourceView = nullptr;
			_resource = nullptr;
		}
	}

	template<>
	RhiVertexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const uint32 strideInBytes
		, const uint32 offsetInBytes /*= 0*/
	)
		: _uploadManager(uploadManager)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Async resource creation requires an RHI device.");
		KEYH_ASSERT(_uploadManager != nullptr, "Async resource creation requires an upload manager.");
		if (data == nullptr)
		{
			KEYH_ASSERT(false, "Async texture and vertex/index buffer creation requires source data.");
			return;
		}

		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		if (_resource == nullptr)
			return;

		_resourceView = makePtr<RhiVertexBufferView>();
		_resourceView->_buffer = _resource.get();
		_resourceView->_offsetInBytes = offsetInBytes;
		_resourceView->_sizeInBytes = bufferDesc._width;
		_resourceView->_strideInBytes = strideInBytes;

		_uploadTicket = _uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	template<>
	RhiIndexBuffer::RhiAsyncUploadResource(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiBufferDesc& bufferDesc
		, const void* data
		, const EIndexFormat indexFormat
		, const uint32 offsetInBytes /*= 0*/
	)
		: _uploadManager(uploadManager)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Async resource creation requires an RHI device.");
		KEYH_ASSERT(_uploadManager != nullptr, "Async resource creation requires an upload manager.");
		if (data == nullptr)
		{
			KEYH_ASSERT(false, "Async texture and vertex/index buffer creation requires source data.");
			return;
		}

		_resource = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		if (_resource == nullptr)
			return;

		_resourceView = makePtr<RhiIndexBufferView>();
		_resourceView->_buffer = _resource.get();
		_resourceView->_offsetInBytes = offsetInBytes;
		_resourceView->_sizeInBytes = bufferDesc._width;
		_resourceView->_format = indexFormat;

		_uploadTicket = _uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, bufferDesc._width
		);
	}

	template<>
	void RhiAsyncBindlessBuffer::update(
		const void* data
		, uint32 sizeInBytes
		, uint32 destinationOffset
	)
	{
		if (_resource == nullptr || _resourceView == nullptr)
		{
			KEYH_ASSERT(false, "Initialize the buffer successfully before requesting an update.");
			return;
		}

		_uploadTicket = _uploadManager->requestBufferUpload(
			_resource.get()
			, data
			, sizeInBytes
			, destinationOffset
		);
	}
}
