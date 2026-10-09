#pragma once
#include "IRhiCommandPool.h"

namespace keyh
{
	class VulkanDevice;

	class VulkanCommandPool : public IRhiCommandPool
	{
	public:
		VulkanCommandPool(VulkanDevice* device, ECommandQueueType queueType, uint32 commandListCount);
		virtual ~VulkanCommandPool() override;

	private:
		VkDevice _nativeDevice = VK_NULL_HANDLE;
		VkCommandPool _commandPool = VK_NULL_HANDLE;
	};
}
