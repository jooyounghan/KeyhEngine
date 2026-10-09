#include "RhiSystemPch.h"
#include "VulkanDevice.h"
#include "VulkanFence.h"

namespace keyh
{
	VulkanFence::VulkanFence(VulkanDevice* device, const RhiFenceDesc& desc)
		: IRhiFence(desc)
		, _device(device)
		, _targetValue(desc._initialValue)
	{
		VkSemaphoreTypeCreateInfo semaphoreTypeCreateInfo = {};
		semaphoreTypeCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
		semaphoreTypeCreateInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		semaphoreTypeCreateInfo.initialValue = desc._initialValue;

		VkSemaphoreCreateInfo semaphoreCreateInfo = {};
		semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		semaphoreCreateInfo.pNext = &semaphoreTypeCreateInfo;

		const VkResult result = vkCreateSemaphore(_device->getNativeDevice(), &semaphoreCreateInfo, nullptr, &_semaphore);
		if (result != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan timeline semaphore. VkResult: %d", result);
	}

	VulkanFence::~VulkanFence()
	{
		if (_semaphore != VK_NULL_HANDLE)
			vkDestroySemaphore(_device->getNativeDevice(), _semaphore, nullptr);
	}

	void VulkanFence::setTargetValue(uint64 value)
	{
		_targetValue = value;
	}

	void VulkanFence::signalFromCpu(uint64 value)
	{
		if (_semaphore == VK_NULL_HANDLE)
			return;

		VkSemaphoreSignalInfo signalInfo = {};
		signalInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
		signalInfo.semaphore = _semaphore;
		signalInfo.value = value;

		const VkResult result = vkSignalSemaphore(_device->getNativeDevice(), &signalInfo);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to signal Vulkan timeline semaphore. VkResult: %d", result);
			return;
		}

		_targetValue = value;
	}

	void VulkanFence::waitForSignal(uint64 timeoutInNanoseconds)
	{
		if (_semaphore == VK_NULL_HANDLE || getCompletedValue() >= _targetValue)
			return;

		VkSemaphoreWaitInfo waitInfo = {};
		waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
		waitInfo.semaphoreCount = 1;
		waitInfo.pSemaphores = &_semaphore;
		waitInfo.pValues = &_targetValue;

		const uint64 timeout = timeoutInNanoseconds == kInvalidUint64 ? UINT64_MAX : timeoutInNanoseconds;
		const VkResult result = vkWaitSemaphores(_device->getNativeDevice(), &waitInfo, timeout);
		if (result != VK_SUCCESS && result != VK_TIMEOUT)
			KEYH_ASSERT_ARGS(false, "Failed to wait for Vulkan timeline semaphore. VkResult: %d", result);
	}

	uint64 VulkanFence::getCompletedValue() const
	{
		if (_semaphore == VK_NULL_HANDLE)
			return 0;

		uint64 completedValue = 0;
		const VkResult result = vkGetSemaphoreCounterValue(_device->getNativeDevice(), _semaphore, &completedValue);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to query Vulkan timeline semaphore value. VkResult: %d", result);
			return 0;
		}

		return completedValue;
	}
}
