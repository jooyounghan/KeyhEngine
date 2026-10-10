#include "RhiSystemPch.h"
#include "VulkanBuffer.h"
#include "VulkanRhiConvert.h"

namespace keyh
{
	static uint32 findVulkanMemoryType(VkPhysicalDevice physicalDevice, uint32 typeFilter, VkMemoryPropertyFlags requiredFlags)
	{
		VkPhysicalDeviceMemoryProperties memoryProperties = {};
		vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
		for (uint32 memoryTypeIndex = 0; memoryTypeIndex < memoryProperties.memoryTypeCount; ++memoryTypeIndex)
		{
			if ((typeFilter & (1u << memoryTypeIndex)) != 0 && (memoryProperties.memoryTypes[memoryTypeIndex].propertyFlags & requiredFlags) == requiredFlags)
				return memoryTypeIndex;
		}
		return kInvalidUint32;
	}

	VulkanBuffer::VulkanBuffer(VkDevice device, VkPhysicalDevice physicalDevice, const RhiBufferDesc& desc)
		: IRhiBuffer(desc)
		, _device(device)
	{
		if (device == VK_NULL_HANDLE || physicalDevice == VK_NULL_HANDLE || desc._dimension != EResourceDimension::Buffer || desc._width == 0)
		{
			KEYH_ASSERT(false, "Vulkan buffer creation requires valid devices, buffer dimension, and nonzero width.");
			return;
		}

		const uint64 bufferSize = desc._width;
		if (bufferSize == 0)
		{
			KEYH_ASSERT(false, "Vulkan buffer size must be nonzero.");
			return;
		}

		VkBufferCreateInfo bufferInfo = {};
		bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bufferInfo.size = bufferSize;
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		bufferInfo.usage = toVulkanBufferUsageFlags();
		const VkResult createResult = vkCreateBuffer(device, &bufferInfo, nullptr, &_buffer);
		if (createResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan buffer. VkResult: %d", createResult);
			return;
		}

		VkMemoryRequirements memoryRequirements = {};
		vkGetBufferMemoryRequirements(device, _buffer, &memoryRequirements);
		const VkMemoryPropertyFlags memoryFlags = toVulkanMemoryPropertyFlags(EHeapType::Default);

		const uint32 memoryTypeIndex = findVulkanMemoryType(physicalDevice, memoryRequirements.memoryTypeBits, memoryFlags);
		if (memoryTypeIndex == kInvalidUint32)
		{
			KEYH_ASSERT(false, "No compatible Vulkan memory type was found for the buffer heap type.");
			return;
		}

		VkMemoryAllocateInfo allocationInfo = {};
		allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocationInfo.allocationSize = memoryRequirements.size;
		allocationInfo.memoryTypeIndex = memoryTypeIndex;
		const VkResult allocateResult = vkAllocateMemory(device, &allocationInfo, nullptr, &_memory);
		if (allocateResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to allocate Vulkan buffer memory. VkResult: %d", allocateResult);
			return;
		}

		const VkResult bindResult = vkBindBufferMemory(device, _buffer, _memory, 0);
		if (bindResult != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to bind Vulkan buffer memory. VkResult: %d", bindResult);
	}

	VulkanBuffer::~VulkanBuffer()
	{
		if (_buffer != VK_NULL_HANDLE)
			vkDestroyBuffer(_device, _buffer, nullptr);
		if (_memory != VK_NULL_HANDLE)
			vkFreeMemory(_device, _memory, nullptr);
	}

	void* VulkanBuffer::map()
	{
		if (_memory == VK_NULL_HANDLE || _isMapped)
		{
			KEYH_ASSERT(false, "Vulkan buffer memory must be valid and unmapped before calling map.");
			return nullptr;
		}
		void* mappedData = nullptr;
		const VkResult result = vkMapMemory(_device, _memory, 0, VK_WHOLE_SIZE, 0, &mappedData);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to map Vulkan buffer memory. VkResult: %d", result);
			return nullptr;
		}
		_isMapped = true;
		return mappedData;
	}

	void VulkanBuffer::unmap()
	{
		if (_memory != VK_NULL_HANDLE && _isMapped)
		{
			vkUnmapMemory(_device, _memory);
			_isMapped = false;
		}
	}
}
