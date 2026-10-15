#include "RhiSystemPch.h"
#include "VulkanDevice.h"
#include "VulkanInstance.h"
#include "VulkanCommandQueue.h"
#include "VulkanCommandPool.h"
#include "VulkanFence.h"
#include "VulkanBuffer.h"
#include "VulkanTexture.h"
#include "VulkanPipelineObject.h"

namespace keyh
{
	VulkanDevice::VulkanDevice(const VulkanPhysicalDeviceInfo* physicalDeviceInfo)
		: _physicalDeviceInfo(physicalDeviceInfo)
	{
	}

	VulkanDevice::~VulkanDevice()
	{
		if (_device != VK_NULL_HANDLE)
			vkDestroyDevice(_device, nullptr);
	}

	bool VulkanDevice::initialize()
	{
		if (_physicalDeviceInfo == nullptr || _physicalDeviceInfo->_physicalDevice == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan physical device must be valid before logical device initialization.");
			return false;
		}

		StaticArray<VkDeviceQueueCreateInfo, kCommandQueueTypeCount>	queueCreateInfos;
		StaticArray<float, kCommandQueueTypeCount>						queuePriorities;
		uint32 queueCreateInfoCount = 0;
		for (uint32 queueTypeIndex = 0; queueTypeIndex < kCommandQueueTypeCount; ++queueTypeIndex)
		{
			const uint32 familyIndex = _physicalDeviceInfo->_queueFamilyIndices[queueTypeIndex];
			if (familyIndex == kInvalidUint32)
			{
				KEYH_ASSERT(false, "Vulkan queue role must map to a family with at least one queue before logical device initialization.");
				return false;
			}

			// check if this family index has already been added to the queue create info list
			bool familyAlreadyAdded = false;
			for (uint32 queueInfoIndex = 0; queueInfoIndex < queueCreateInfoCount; ++queueInfoIndex)
			{
				if (queueCreateInfos[queueInfoIndex].queueFamilyIndex == familyIndex)
				{
					familyAlreadyAdded = true;
					break;
				}
			}

			if (familyAlreadyAdded)
				continue;

			queuePriorities[queueCreateInfoCount] = 1.0f;
			VkDeviceQueueCreateInfo& queueCreateInfo = queueCreateInfos[queueCreateInfoCount];
			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = familyIndex;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriorities[queueCreateInfoCount];
			++queueCreateInfoCount;
		}

		VkPhysicalDeviceTimelineSemaphoreFeatures timelineSemaphoreFeatures = {};
		timelineSemaphoreFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES;
		VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures = {};
		dynamicRenderingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
		timelineSemaphoreFeatures.pNext = &dynamicRenderingFeatures;
		VkPhysicalDeviceProperties physicalDeviceProperties = {};
		vkGetPhysicalDeviceProperties(_physicalDeviceInfo->_physicalDevice, &physicalDeviceProperties);
		if (physicalDeviceProperties.apiVersion < VK_API_VERSION_1_2)
		{
			KEYH_ASSERT(false, "Vulkan 1.2 or later is required for timeline semaphore fences.");
			return false;
		}

		VkPhysicalDeviceFeatures2 physicalDeviceFeatures = {};
		physicalDeviceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
		physicalDeviceFeatures.pNext = &timelineSemaphoreFeatures;
		vkGetPhysicalDeviceFeatures2(_physicalDeviceInfo->_physicalDevice, &physicalDeviceFeatures);
		if (timelineSemaphoreFeatures.timelineSemaphore != VK_TRUE)
		{
			KEYH_ASSERT(false, "Vulkan physical device must support timeline semaphores for fence operations.");
			return false;
		}
		if (physicalDeviceProperties.apiVersion < VK_API_VERSION_1_3 || dynamicRenderingFeatures.dynamicRendering != VK_TRUE)
		{
			KEYH_ASSERT(false, "Vulkan physical device must support dynamic rendering for graphics pipelines.");
			return false;
		}

		VkDeviceCreateInfo deviceCreateInfo = {};
		deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		deviceCreateInfo.queueCreateInfoCount = queueCreateInfoCount;
		deviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data();
		timelineSemaphoreFeatures.timelineSemaphore = VK_TRUE;
		dynamicRenderingFeatures.dynamicRendering = VK_TRUE;
		deviceCreateInfo.pNext = &timelineSemaphoreFeatures;

		const VkResult deviceResult = vkCreateDevice(_physicalDeviceInfo->_physicalDevice, &deviceCreateInfo, nullptr, &_device);
		if (deviceResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan logical device. VkResult: %d", deviceResult);
			return false;
		}

		return true;
	}
	Ptr<IRhiCommandQueue> VulkanDevice::createCommandQueue(ECommandQueueType commandQueueType)
	{
		const uint32 queueTypeIndex = static_cast<uint32>(commandQueueType);
		if (_device == VK_NULL_HANDLE || queueTypeIndex >= kCommandQueueTypeCount)
		{
			KEYH_ASSERT(false, "Vulkan device must be initialized and queue type must be valid before creating a command queue.");
			return {};
		}

		return makePtr<VulkanCommandQueue>(this, commandQueueType);
	}

	Ptr<IRhiCommandPool> VulkanDevice::createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount)
	{
		const uint32 queueTypeIndex = static_cast<uint32>(commandQueueType);
		if (_device == VK_NULL_HANDLE || queueTypeIndex >= kCommandQueueTypeCount || commandListCount == 0)
		{
			KEYH_ASSERT(false, "Vulkan device and queue type must be valid and command list count must be nonzero before creating a command pool.");
			return {};
		}

		return makePtr<VulkanCommandPool>(this, commandQueueType, commandListCount);
	}

	Ptr<IRhiSwapChain> VulkanDevice::createSwapChain(const RHISwapChainDesc&, IRhiCommandQueue*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan swap chains are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiBuffer> VulkanDevice::createBuffer(const RhiBufferDesc& desc)
	{
		if (_device == VK_NULL_HANDLE || _physicalDeviceInfo == nullptr)
		{
			KEYH_ASSERT(false, "Vulkan device must be initialized before creating a buffer.");
			return {};
		}
		Ptr<VulkanBuffer> buffer = makePtr<VulkanBuffer>(_device, _physicalDeviceInfo->_physicalDevice, desc);
		if (buffer->getNativeBuffer() == VK_NULL_HANDLE)
			return {};
		return Ptr<IRhiBuffer>(keyh::move(buffer));
	}

	Ptr<IRhiTexture> VulkanDevice::createTexture(const RhiTextureDesc& desc)
	{
		if (_device == VK_NULL_HANDLE || _physicalDeviceInfo == nullptr)
		{
			KEYH_ASSERT(false, "Vulkan device must be initialized before creating a texture.");
			return {};
		}
		Ptr<VulkanTexture> texture = makePtr<VulkanTexture>(_device, _physicalDeviceInfo->_physicalDevice, desc);
		if (texture->getNativeImage() == VK_NULL_HANDLE)
			return {};
		return Ptr<IRhiTexture>(keyh::move(texture));
	}

	Ptr<IRhiSampler> VulkanDevice::createSampler(const RhiStaticSamplerDesc&)
	{
		KEYH_ASSERT_DEV(false, "Vulkan samplers are not implemented in this initialization stage.");
		return {};
	}

	Ptr<IRhiFence> VulkanDevice::createFence(const RhiFenceDesc& desc)
	{
		return makePtr<VulkanFence>(this, desc);
	}

	Ptr<IRhiPipelineObject> VulkanDevice::createPipeline(const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache)
	{
		KEYH_ASSERT_DEV(pipelineTemplate != nullptr, "A pipeline template is required to create a Vulkan pipeline object.");
		KEYH_ASSERT_DEV(shaderCache != nullptr, "A shader cache is required to create a Vulkan pipeline object.");
		if (pipelineTemplate == nullptr || shaderCache == nullptr)
			return {};
		if (_device == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan device must be initialized before creating a pipeline.");
			return {};
		}
		Ptr<VulkanPipelineObject> pipeline = makePtr<VulkanPipelineObject>(_device, pipelineTemplate, shaderCache);
		if (pipeline->isValid() == false)
			return {};
		return Ptr<IRhiPipelineObject>(keyh::move(pipeline));
	}

	void VulkanDevice::allocateMemoryHeap()
	{}
}
