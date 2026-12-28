#pragma once
#include "RhiEnum.h"
namespace keyh
{
	class IRhiAdapter;
	class IRhiCommandQueue;
	class IRhiCommandPool;
	class IRhiSwapChain;
	class IRhiBuffer;
	class IRhiTexture;
	class IRhiBindlessHandle;
	class IRhiSampler;
	class IRhiFence;
	class IRhiPipelineObject;
	class PipelineTemplate;

	class ShaderCache;
	struct RhiRasterizerState;
	struct RhiBlendState;
	struct RhiDepthStencilState;
	struct RhiInputLayoutState;
	struct RhiRenderTargetState;


	class RhiPipelineResourceLayout;

	struct RHISwapChainDesc;
	struct RhiBufferDesc;
	struct RhiTextureDesc;
	struct RhiSamplerDesc;
	struct RhiFenceDesc;

	struct RhiAdapterInfo
	{
		StaticStringW	description;
		size_t			dedicatedVideoMemory = 0;
		size_t			dedicatedSystemMemory = 0;
		size_t			sharedSystemMemory = 0;
		uint32			vendorId = kInvalidUint32;
		uint32			deviceId = kInvalidUint32;
		bool			isSoftware = false;
	};

	class IRhiDevice
	{
	public:
		IRhiDevice() = default;
		virtual ~IRhiDevice() = default;

	public:
		virtual bool initialize() = 0;

	public:
		virtual Ptr<IRhiCommandQueue>			createCommandQueue(ECommandQueueType commandQueueType) = 0;
		virtual Ptr<IRhiCommandPool>			createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount = 1) = 0;
		virtual Ptr<IRhiSwapChain>				createSwapChain(const RHISwapChainDesc& desc, IRhiCommandQueue* presentQueue) = 0;
		virtual Ptr<IRhiBuffer>					createBuffer(const RhiBufferDesc& desc, EHeapType heapType = EHeapType::Default) = 0;
		virtual Ptr<IRhiBindlessHandle>			createBufferBindlessHandle(IRhiBuffer* buffer) = 0;
		virtual Ptr<IRhiTexture>				createTexture(const RhiTextureDesc& desc) = 0;
		virtual Ptr<IRhiBindlessHandle>			createTextureBindlessHandle(IRhiTexture* texture, bool isCubeMap = false) = 0;
		virtual Ptr<IRhiSampler>				createSampler(const RhiSamplerDesc& desc) = 0;
		virtual Ptr<IRhiFence>					createFence(const RhiFenceDesc& desc) = 0;

	public:
		virtual Ptr<IRhiPipelineObject> createGraphicsPipeline(
			const PipelineTemplate& pipelineTemplate
			, const ShaderCache& shaderCache
			, const RhiPipelineResourceLayout& pipelineResourceLayout
			, const RhiRasterizerState& rasterizerState
			, const RhiBlendState& blendState
			, const RhiDepthStencilState& depthStencilState
			, const RhiInputLayoutState& inputLayoutState
			, const RhiRenderTargetState& renderTargetState
		) = 0;
		virtual Ptr<IRhiPipelineObject>	createComputePipeline(
			const PipelineTemplate& pipelineTemplate
			, const ShaderCache& shaderCache
			, const RhiPipelineResourceLayout& pipelineResourceLayout
		) = 0;

	public:
		virtual void					allocateMemoryHeap() = 0;
	};
}
