#pragma once
#include "RhiEnum.h"
#include "RhiUploadTicket.h"

namespace keyh
{
	class IRhiBuffer;
	class IRhiDevice;
	class IRhiCommandQueue;
	class IRhiCommandPool;
	class IRhiFence;
	class RhiUploadManager
	{
		friend class RhiUploadTicket;

	public:
		RhiUploadManager(IRhiDevice* rhiDevice);
		~RhiUploadManager();

	public:
		RhiUploadManager(const RhiUploadManager&) = delete;
		RhiUploadManager& operator=(const RhiUploadManager&) = delete;

	public:
		RhiUploadTicket requestBufferUpload(
			IRhiBuffer* defaultBuffer
			, const void* data
			, uint64 sizeInBytes
			, uint64 destinationOffset = 0
		);

	public:
		void submitUploads();

	private:
		IRhiDevice* _rhiDevice = nullptr;

	private:
		Ptr<IRhiCommandQueue>		_commandQueue;
		Ptr<IRhiCommandPool>		_commandPool;
		Ptr<IRhiFence>				_completionFence;
		uint64						_nextFenceValue = 1;

	private:
		struct BufferUploadRequest
		{
			Ptr<IRhiBuffer> _stagingBuffer;
			IRhiBuffer*		_defaultBuffer = nullptr;
			uint64			_sizeInBytes = 0;
			uint64			_destinationOffset = 0;
		};
		Vector<BufferUploadRequest>	_pendingUploads;

	private:
		bool isUploadComplete(uint64 completionValue) const;
	};
}
