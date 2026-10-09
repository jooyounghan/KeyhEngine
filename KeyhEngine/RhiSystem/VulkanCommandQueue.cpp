#include "RhiSystemPch.h"
#include "VulkanCommandQueue.h"
#include "VulkanDevice.h"
#include "VulkanInstance.h"
#include "VulkanCommandList.h"
#include "VulkanFence.h"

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

	void VulkanCommandQueue::executeCommandLists(const IRhiCommandList* const* commandLists, uint32 commandListCount, IRhiFence* signalFence, uint64 signalValue)
	{
		if (_queue == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan command queue must be valid before submitting command lists.");
			return;
		}

		VulkanFence* vulkanFence = dynamic_cast<VulkanFence*>(signalFence);
		if (vulkanFence == nullptr || vulkanFence->getNativeSemaphore() == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan command queue submission requires a valid Vulkan timeline fence for completion tracking.");
			return;
		}

		if (commandListCount > 0 && commandLists == nullptr)
		{
			KEYH_ASSERT(false, "Command list array must be valid when submitting one or more command lists.");
			return;
		}

		Vector<VkCommandBuffer> nativeCommandBuffers;
		nativeCommandBuffers.resize(commandListCount);
		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
		{
			if (commandLists[commandListIndex] == nullptr)
			{
				KEYH_ASSERT(false, "Every submitted command list must be valid.");
				return;
			}

			const VulkanCommandList* vulkanCommandList = dynamic_cast<const VulkanCommandList*>(commandLists[commandListIndex]);
			if (vulkanCommandList == nullptr)
			{
				KEYH_ASSERT(false, "Vulkan command queue can only submit Vulkan command lists.");
				return;
			}

			nativeCommandBuffers[commandListIndex] = vulkanCommandList->getNativeCommandBuffer();
		}

		VkSubmitInfo submitInfo = {};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = commandListCount;
		submitInfo.pCommandBuffers = commandListCount > 0 ? nativeCommandBuffers.data() : nullptr;
		const VkSemaphore signalSemaphore = vulkanFence->getNativeSemaphore();
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores = &signalSemaphore;

		VkTimelineSemaphoreSubmitInfo timelineSubmitInfo = {};
		timelineSubmitInfo.sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
		timelineSubmitInfo.signalSemaphoreValueCount = 1;
		timelineSubmitInfo.pSignalSemaphoreValues = &signalValue;
		submitInfo.pNext = &timelineSubmitInfo;

		const VkResult result = vkQueueSubmit(_queue, 1, &submitInfo, VK_NULL_HANDLE);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to submit Vulkan command buffers. VkResult: %d", result);
			return;
		}

		vulkanFence->setTargetValue(signalValue);
	}
}
