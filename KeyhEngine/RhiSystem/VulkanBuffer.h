#pragma once
#include "IRhiBuffer.h"

namespace keyh
{
	class VulkanBuffer : public IRhiBuffer
	{
	public:
		VulkanBuffer(VkDevice device, VkPhysicalDevice physicalDevice, const RhiBufferDesc& desc);
		~VulkanBuffer() override;

		void* map() override;
		void unmap() override;
		inline VkBuffer getNativeBuffer() const { return _buffer; }

	private:
		VkDevice _device = VK_NULL_HANDLE;
		VkBuffer _buffer = VK_NULL_HANDLE;
		VkDeviceMemory _memory = VK_NULL_HANDLE;
		bool _isMapped = false;
	};
}
