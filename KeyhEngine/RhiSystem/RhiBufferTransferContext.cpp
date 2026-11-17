#include "RhiSystemPch.h"
#include "RhiBufferTransferContext.h"
#include "IRhiBuffer.h"
#include "IRhiDevice.h"
#include "RhiUploadManager.h"

namespace keyh
{
	bool RhiBufferTransferContext::initialize(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const void* data
		, uint32 sizeInBytes
	)
	{
		if (rhiDevice == nullptr || uploadManager == nullptr || data == nullptr || sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Buffer upload requires valid RHI services and non-empty data.");
			return false;
		}

		RhiBufferDesc desc;
		desc._width = sizeInBytes;
		desc._dimension = EResourceDimension::Buffer;
		_uploadBuffer = rhiDevice->createBuffer(desc, EHeapType::Upload);
		if (_uploadBuffer == nullptr)
			return false;

		void* mappedData = _uploadBuffer->map();
		if (mappedData == nullptr)
			return false;
		memcpy(mappedData, data, sizeInBytes);
		_uploadBuffer->unmap();

		desc._resourceStateFlags = EResourceState::CopyDest;
		_defaultBuffer = rhiDevice->createBuffer(desc, EHeapType::Default);
		if (_defaultBuffer == nullptr)
			return false;

		_uploadTicket = uploadManager->requestBufferUpload(_uploadBuffer.get(), _defaultBuffer.get(), sizeInBytes);
		return _uploadTicket.isValid();
	}
}
