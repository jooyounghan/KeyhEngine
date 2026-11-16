#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiBuffer;
	class IRhiDevice;
	class IRhiCommandQueue;
	class IRhiCommandPool;
	class IRhiFence;
	class RhiUploadManager;

	class RhiUploadTicket
	{
		friend class RhiUploadManager;

	public:
		RhiUploadTicket() = default;

	public:
		bool isComplete() const;
		bool isValid() const { return _manager != nullptr && _completionValue != 0; }

	private:
		RhiUploadTicket(const RhiUploadManager* manager, uint64 completionValue)
			: _manager(manager)
			, _completionValue(completionValue)
		{}

	private:
		const RhiUploadManager* _manager = nullptr;
		uint64 _completionValue = 0;
	};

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
			IRhiBuffer* uploadBuffer
			, IRhiBuffer* defaultBuffer
			, uint64 sizeInBytes
			, uint64 destinationOffset = 0
			, uint64 sourceOffset = 0
		);

	public:
		void submitUploads();

	private:
		struct BufferUploadRequest
		{
			IRhiBuffer* _uploadBuffer = nullptr;
			IRhiBuffer* _defaultBuffer = nullptr;
			uint64 _sizeInBytes = 0;
			uint64 _destinationOffset = 0;
			uint64 _sourceOffset = 0;
		};

	private:
		IRhiDevice* _rhiDevice = nullptr;

	private:
		Ptr<IRhiCommandQueue>	_commandQueue;
		Ptr<IRhiCommandPool>	_commandPool;
		Ptr<IRhiFence>			_completionFence;
		uint64					_nextFenceValue = 1;
		Vector<BufferUploadRequest>	_pendingUploads;

	private:
		bool isUploadComplete(uint64 completionValue) const;
	};
}
