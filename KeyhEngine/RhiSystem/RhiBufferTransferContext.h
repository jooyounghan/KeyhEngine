#pragma once
#include "TypeCommon.h"
#include "RhiUploadTicket.h"

namespace keyh
{
	class IRhiBuffer;
	class IRhiDevice;
	class RhiUploadManager;

	class RhiBufferTransferContext
	{
	public:
		bool initialize(IRhiDevice* rhiDevice, RhiUploadManager* uploadManager, const void* data, uint32 sizeInBytes);

	public:
		inline IRhiBuffer* getBuffer() const { return _defaultBuffer.get(); }
		inline bool isValid() const { return _defaultBuffer != nullptr && _uploadTicket.isValid(); }

	private:
		Ptr<IRhiBuffer> _uploadBuffer;
		Ptr<IRhiBuffer> _defaultBuffer;
		RhiUploadTicket _uploadTicket;
	};
}
