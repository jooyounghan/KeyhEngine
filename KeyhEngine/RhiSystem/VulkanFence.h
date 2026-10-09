#pragma once
#include "IRhiFence.h"

namespace keyh
{
	class VulkanDevice;

	class VulkanFence : public IRhiFence
	{
	public:
		VulkanFence(VulkanDevice* device, const RhiFenceDesc& desc);
		~VulkanFence() override;

	public:
		virtual void setTargetValue(uint64 value) override;
		virtual void signalFromCpu(uint64 value) override;
		virtual void waitForSignal(uint64 timeoutInNanoseconds) override;
		virtual uint64 getCompletedValue() const override;

	public:
		inline VkSemaphore getNativeSemaphore() const { return _semaphore; }

	private:
		VulkanDevice* _device = nullptr;
		VkSemaphore _semaphore = VK_NULL_HANDLE;
		uint64 _targetValue = 0;
	};
}
