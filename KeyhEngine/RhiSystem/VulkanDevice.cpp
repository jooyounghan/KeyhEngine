#include "RhiSystemPch.h"
#include "VulkanDevice.h"

namespace keyh
{
	VulkanDevice::VulkanDevice(VkPhysicalDevice physicalDevice)
		: _physicalDevice(physicalDevice)
	{}

	bool VulkanDevice::initialize()
	{
		if (_physicalDevice == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan physical device must be valid before initialization.");
			return false;
		}

		VkPhysicalDeviceProperties properties = {};
		vkGetPhysicalDeviceProperties(_physicalDevice, &properties);
		_adapterInfo.description = properties.deviceName;
		_adapterInfo.vendorId = properties.vendorID;
		_adapterInfo.deviceId = properties.deviceID;
		_adapterInfo.isSoftware = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;

		VkPhysicalDeviceMemoryProperties memoryProperties = {};
		vkGetPhysicalDeviceMemoryProperties(_physicalDevice, &memoryProperties);
		for (uint32 index = 0; index < memoryProperties.memoryHeapCount; ++index)
		{
			const VkMemoryHeap& memoryHeap = memoryProperties.memoryHeaps[index];
			if ((memoryHeap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0)
				_adapterInfo.dedicatedVideoMemory += static_cast<size_t>(memoryHeap.size);
			else
				_adapterInfo.sharedSystemMemory += static_cast<size_t>(memoryHeap.size);
		}

		return true;
	}

	Ptr<IRhiCommandQueue> VulkanDevice::createCommandQueue(ECommandQueueType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan command queues are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiCommandPool> VulkanDevice::createCommandPool(ECommandQueueType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan command pools are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiSwapChain> VulkanDevice::createSwapChain(const RHISwapChainDesc&, IRhiCommandQueue*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan swap chains are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiBuffer> VulkanDevice::createBuffer(const RhiBufferDesc&, EHeapType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan buffers are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiTexture> VulkanDevice::createTexture(const RhiTextureDesc&, EHeapType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan textures are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiSampler> VulkanDevice::createSampler(const RhiStaticSamplerDesc&)
	{
		KEYH_ASSERT_DEV(false, "Vulkan samplers are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiFence> VulkanDevice::createFence(const RhiFenceDesc&)
	{
		KEYH_ASSERT_DEV(false, "Vulkan fences are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiPipelineObject> VulkanDevice::createPipeline(const PipelineTemplate&, const ShaderCache&)
	{
		KEYH_ASSERT_DEV(false, "Vulkan pipelines are not implemented in this initialization stage.");
		return {};
	}

	void VulkanDevice::allocateMemoryHeap()
	{}
}
