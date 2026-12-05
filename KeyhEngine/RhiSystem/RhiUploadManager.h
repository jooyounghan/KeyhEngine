#pragma once
#include "RhiEnum.h"
#include "RhiUploadTicket.h"
#include "IRhiTexture.h"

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

		RhiUploadTicket requestTextureUpload(
			IRhiTexture* texture
			, const void* data
			, const Vector<RhiTextureSubresourceData>& subresources
		);

	public:
		void submitUploads();
		void waitForUploads();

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
			uint64			_stagingBufferOffset = 0;
		};
		Vector<BufferUploadRequest>	_pendingUploads;

		struct TextureUploadRequest
		{
			Ptr<IRhiBuffer>				_stagingBuffer;
			IRhiTexture*				_texture = nullptr;
			Vector<RhiTextureFootprint> _footprints;
		};
		Vector<TextureUploadRequest> _pendingTextureUploads;

		struct SubmittedUpload
		{
			Ptr<IRhiBuffer> _stagingBuffer;
			uint64 _completionValue = 0;
		};
		Vector<SubmittedUpload> _submittedUploads;

	private:
		Ptr<IRhiBuffer>		_stagingBuffer;
		byte*				_stagingBufferMappedData = nullptr;
		uint64				_stagingBufferCapacity = 0;
		uint64				_stagingBufferHead = 0;

	private:
		bool allocateStagingBuffer(uint64 sizeInBytes, Ptr<IRhiBuffer>& temporaryBuffer, uint64& offset);
		bool isUploadComplete(uint64 completionValue) const;
		void reclaimCompletedUploads();
	};
}
