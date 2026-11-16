#pragma once
namespace keyh
{
	class IRhiDevice;
	class IRhiCommandQueue;
	class IRhiCommandPool;
	class IRhiFence;

	class RhiUploadManager
	{
	public:
		RhiUploadManager(IRhiDevice* rhiDevice);
		~RhiUploadManager();

	public:
		RhiUploadManager(const RhiUploadManager&) = delete;
		RhiUploadManager& operator=(const RhiUploadManager&) = delete;

	public:
		void uploadBuffer(const void* data, uint32 sizeInBytes, EResourceState finalState);


	private:
		IRhiDevice* _rhiDevice = nullptr;

	private:
		Ptr<IRhiCommandQueue>	_commandQueue;
		Ptr<IRhiCommandPool>	_commandPool;
		Ptr<IRhiFence>			_completionFence;
		uint64					_nextFenceValue = 1;
	};
}
