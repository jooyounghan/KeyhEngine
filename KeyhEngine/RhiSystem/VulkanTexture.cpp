#include "RhiSystemPch.h"
#include "VulkanTexture.h"
#include "VulkanRhiConvert.h"

namespace keyh
{
	VulkanTexture::VulkanTexture(VkDevice device, VkPhysicalDevice physicalDevice, const RhiTextureDesc& desc)
		: IRhiTexture(desc)
		, _device(device)
	{
		if (device == VK_NULL_HANDLE || physicalDevice == VK_NULL_HANDLE || desc._width == 0 || desc._height == 0 || desc._depthOrArraySize == 0 || desc._mipLevels == 0)
		{
			KEYH_ASSERT(false, "Vulkan texture creation requires valid devices and nonzero dimensions and mip count.");
			return;
		}
		const VkImageType imageType = toVulkanImageType(desc._dimension);
		if (imageType == VK_IMAGE_TYPE_MAX_ENUM)
		{
			KEYH_ASSERT(false, "Vulkan texture dimension must be 1D, 2D, or 3D.");
			return;
		}
		if (!isVulkanImageResourceFlagSetSupported(desc._resourceFlags))
		{
			KEYH_ASSERT(false, "Vulkan texture acceleration structure resources are not supported.");
			return;
		}

		const VkFormat format = toVulkanFormat(desc._format);
		if (format == VK_FORMAT_UNDEFINED)
		{
			KEYH_ASSERT(false, "Vulkan texture format is not supported by the current RHI format mapping.");
			return;
		}

		VkImageCreateInfo imageInfo = {};
		imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		imageInfo.imageType = imageType;
		imageInfo.format = format;
		imageInfo.extent.width = desc._width;
		imageInfo.extent.height = desc._dimension == EResourceDimension::Texture1D ? 1 : desc._height;
		imageInfo.extent.depth = desc._dimension == EResourceDimension::Texture3D ? desc._depthOrArraySize : 1;
		imageInfo.mipLevels = desc._mipLevels;
		imageInfo.arrayLayers = desc._dimension == EResourceDimension::Texture2D ? desc._depthOrArraySize : 1;
		imageInfo.samples = toVulkanSampleCount(desc._sampleCount);
		if (imageInfo.samples == 0)
		{
			KEYH_ASSERT(false, "Vulkan texture sample count must be one of 1, 2, 4, 8, 16, 32, or 64.");
			return;
		}
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.usage = toVulkanImageUsageFlags(desc._resourceFlags);
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		const VkResult createResult = vkCreateImage(device, &imageInfo, nullptr, &_image);
		if (createResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan image. VkResult: %d", createResult);
			return;
		}

		VkMemoryRequirements memoryRequirements = {};
		vkGetImageMemoryRequirements(device, _image, &memoryRequirements);
		VkPhysicalDeviceMemoryProperties memoryProperties = {};
		vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
		uint32 memoryTypeIndex = kInvalidUint32;
		for (uint32 index = 0; index < memoryProperties.memoryTypeCount; ++index)
		{
			if ((memoryRequirements.memoryTypeBits & (1u << index)) != 0 && (memoryProperties.memoryTypes[index].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0)
			{
				memoryTypeIndex = index;
				break;
			}
		}
		if (memoryTypeIndex == kInvalidUint32)
		{
			KEYH_ASSERT(false, "No device local Vulkan memory type was found for the texture.");
			return;
		}

		VkMemoryAllocateInfo allocationInfo = {};
		allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocationInfo.allocationSize = memoryRequirements.size;
		allocationInfo.memoryTypeIndex = memoryTypeIndex;
		const VkResult allocateResult = vkAllocateMemory(device, &allocationInfo, nullptr, &_memory);
		if (allocateResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to allocate Vulkan texture memory. VkResult: %d", allocateResult);
			return;
		}
		const VkResult bindResult = vkBindImageMemory(device, _image, _memory, 0);
		if (bindResult != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to bind Vulkan texture memory. VkResult: %d", bindResult);
	}

	VulkanTexture::~VulkanTexture()
	{
		if (_image != VK_NULL_HANDLE)
			vkDestroyImage(_device, _image, nullptr);
		if (_memory != VK_NULL_HANDLE)
			vkFreeMemory(_device, _memory, nullptr);
	}
}
