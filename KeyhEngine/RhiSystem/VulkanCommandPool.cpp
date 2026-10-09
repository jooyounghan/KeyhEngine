#include "RhiSystemPch.h"
#include "VulkanCommandPool.h"
#include "VulkanCommandList.h"
#include "VulkanDevice.h"
#include "VulkanInstance.h"

namespace keyh
{
	VulkanCommandPool::VulkanCommandPool(VulkanDevice* device, ECommandQueueType queueType, uint32 commandListCount)
		: IRhiCommandPool(queueType, commandListCount)
	{
		if (device == nullptr || device->getNativeDevice() == VK_NULL_HANDLE || commandListCount == 0)
		{
			KEYH_ASSERT(false, "Vulkan device must be initialized and command list count must be nonzero before creating a command pool.");
			return;
		}
		_nativeDevice = device->getNativeDevice();

		const VulkanPhysicalDeviceInfo* physicalDeviceInfo = device->getPhysicalDeviceInfo();
		const uint32 queueTypeIndex = static_cast<uint32>(queueType);
		if (physicalDeviceInfo == nullptr || queueTypeIndex >= kCommandQueueTypeCount)
		{
			KEYH_ASSERT(false, "Vulkan command queue type and physical device must be valid before command pool creation.");
			return;
		}

		const uint32 queueFamilyIndex = physicalDeviceInfo->_queueFamilyIndices[queueTypeIndex];
		if (queueFamilyIndex == kInvalidUint32)
		{
			KEYH_ASSERT(false, "Vulkan command pool queue role must map to a valid queue family.");
			return;
		}

		VkCommandPoolCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		createInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		createInfo.queueFamilyIndex = queueFamilyIndex;

		const VkResult result = vkCreateCommandPool(_nativeDevice, &createInfo, nullptr, &_commandPool);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan command pool. VkResult: %d", result);
			return;
		}

		Vector<VkCommandBuffer> commandBuffers;
		commandBuffers.resize(commandListCount);
		VkCommandBufferAllocateInfo allocateInfo = {};
		allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocateInfo.commandPool = _commandPool;
		allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocateInfo.commandBufferCount = commandListCount;

		const VkResult allocateResult = vkAllocateCommandBuffers(_nativeDevice, &allocateInfo, commandBuffers.data());
		if (allocateResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to preallocate Vulkan command buffers. VkResult: %d", allocateResult);
			_commandLists.resize(0);
			return;
		}

		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
			_commandLists[commandListIndex] = makePtr<IRhiCommandList, VulkanCommandList>(commandBuffers[commandListIndex], _queueType);
	}

	VulkanCommandPool::~VulkanCommandPool()
	{
		if (_commandPool != VK_NULL_HANDLE)
			vkDestroyCommandPool(_nativeDevice, _commandPool, nullptr);
	}

}
