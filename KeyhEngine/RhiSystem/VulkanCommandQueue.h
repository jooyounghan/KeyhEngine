#pragma once
#include "IRhiCommandQueue.h"

namespace keyh
{
	class VulkanDevice;

	class VulkanCommandQueue : public IRhiCommandQueue
	{
	public:
		VulkanCommandQueue(VulkanDevice* device, ECommandQueueType commandQueueType);
		virtual ~VulkanCommandQueue() override = default;

	public:
		virtual void executeCommandLists(const IRhiCommandList* const* commandLists, uint32 commandListCount, IRhiFence* signalFence, uint64 signalValue) override;

	public:
		inline VkQueue getNativeQueue() const { return _queue; }

	private:
		VkQueue _queue = VK_NULL_HANDLE;
	};
}
