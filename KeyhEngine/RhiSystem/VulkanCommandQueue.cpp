#include "RhiSystemPch.h"
#include "VulkanCommandQueue.h"
#include "VulkanDevice.h"
#include "VulkanInstance.h"

namespace keyh
{
	VulkanCommandQueue::VulkanCommandQueue(VulkanDevice* device, ECommandQueueType commandQueueType)
	{
		if (device == nullptr)
		{
			KEYH_ASSERT(false, "Vulkan device must be valid before creating a command queue.");
			return;
		}

		const VulkanPhysicalDeviceInfo* physicalDeviceInfo = device->getPhysicalDeviceInfo();
		const uint32 queueTypeIndex = static_cast<uint32>(commandQueueType);
		if (physicalDeviceInfo == nullptr || queueTypeIndex >= kCommandQueueTypeCount)
		{
			KEYH_ASSERT(false, "Vulkan command queue type and physical device must be valid before queue creation.");
			return;
		}

		const uint32 queueFamilyIndex = physicalDeviceInfo->_queueFamilyIndices[queueTypeIndex];
		if (queueFamilyIndex == kInvalidUint32)
		{
			KEYH_ASSERT(false, "Vulkan command queue role must map to a valid queue family before queue creation.");
			return;
		}

		vkGetDeviceQueue(device->getNativeDevice(), queueFamilyIndex, 0, &_queue);
	}

	void VulkanCommandQueue::executeCommandLists()
	{}
}
