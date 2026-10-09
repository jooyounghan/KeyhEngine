#pragma once
#include "IRhiDevice.h"

namespace keyh
{
	struct VulkanPhysicalDeviceInfo;

	class VulkanCommandQueue;
	class VulkanCommandPool;
	class VulkanSwapChain;
	class VulkanBuffer;
	class VulkanTexture;
	class VulkanSampler;
	class VulkanFence;
	class VulkanPipelineObject;

	class VulkanDevice : public IRhiDevice
	{
	public:
		VulkanDevice(const VulkanPhysicalDeviceInfo* physicalDeviceInfo);
		virtual ~VulkanDevice() override;

	public:
		inline VkDevice getNativeDevice() const { return _device; }
		inline const VulkanPhysicalDeviceInfo* getPhysicalDeviceInfo() const { return _physicalDeviceInfo; }

	public:
		virtual bool initialize() override;

	public:
		virtual Ptr<IRhiCommandQueue> createCommandQueue(ECommandQueueType commandQueueType) override;
		virtual Ptr<IRhiCommandPool> createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount = 1) override;
		virtual Ptr<IRhiSwapChain> createSwapChain(const RHISwapChainDesc& desc, IRhiCommandQueue* presentQueue) override;
		virtual Ptr<IRhiBuffer> createBuffer(const RhiBufferDesc& desc, EHeapType heapType) override;
		virtual Ptr<IRhiTexture> createTexture(const RhiTextureDesc& desc, EHeapType heapType) override;
		virtual Ptr<IRhiSampler> createSampler(const RhiStaticSamplerDesc& desc) override;
		virtual Ptr<IRhiFence> createFence(const RhiFenceDesc& desc) override;
		virtual Ptr<IRhiPipelineObject> createPipeline(const PipelineTemplate& pipelineTemplate, const ShaderCache& shaderCache) override;
		virtual void allocateMemoryHeap() override;

	private:
		const VulkanPhysicalDeviceInfo* _physicalDeviceInfo = nullptr;
		VkDevice						_device = VK_NULL_HANDLE;
		bool							_timelineSemaphoreSupported = false;
	};
}
