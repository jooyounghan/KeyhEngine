#pragma once
#include "IRhiDevice.h"

namespace keyh
{
	class D3D12GlobalResourceHeap;
	class RhiPipelineResourceLayout;

	class D3D12Device : public IRhiDevice
	{
	public:
		D3D12Device(Microsoft::WRL::ComPtr<IDXGIAdapter4> adapter);
		virtual ~D3D12Device() = default;

	private:
		Microsoft::WRL::ComPtr<IDXGIAdapter4>			_adapter;
		Microsoft::WRL::ComPtr<ID3D12Device>			_device;
		mutable Microsoft::WRL::ComPtr<IDXGIFactory7>	_factory;

	private:
		Ptr<D3D12GlobalResourceHeap>		_cbvSrvUavHeap;
		Ptr<D3D12GlobalResourceHeap>		_samplerHeap;

	private:
		Microsoft::WRL::ComPtr<ID3D12RootSignature> _commonRootSignature;
		bool createRootSignature(const RhiPipelineResourceLayout& layout, Microsoft::WRL::ComPtr<ID3D12RootSignature>& rootSignature);

	public:
		inline IDXGIFactory7*			getDxgiFactory() const { return _factory.Get(); }
		inline IDXGIAdapter4*			getDxgiAdapter() const { return _adapter.Get(); }
		inline ID3D12Device*			getNativeDevice() const { return _device.Get(); }
		inline D3D12GlobalResourceHeap* getCbvSrvUavHeap() const { return _cbvSrvUavHeap.get(); }
		inline D3D12GlobalResourceHeap* getSamplerHeap() const { return _samplerHeap.get(); }
		inline ID3D12RootSignature*		getCommonRootSignature() const { return _commonRootSignature.Get(); }

	public:
		virtual bool initialize() override;

	public:
		virtual Ptr<IRhiCommandQueue>			createCommandQueue(ECommandQueueType commandQueueType) override;
		virtual Ptr<IRhiCommandPool>			createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount = 1) override;
		virtual Ptr<IRhiSwapChain>				createSwapChain(const RHISwapChainDesc& desc, IRhiCommandQueue* presentQueue) override;
		virtual Ptr<IRhiBuffer>					createBuffer(const RhiBufferDesc& desc, EHeapType heapType = EHeapType::Default) override;
		virtual Ptr<IRhiBindlessHandle>	createBufferBindlessHandle(IRhiBuffer* buffer) override;
		virtual Ptr<IRhiTexture>				createTexture(const RhiTextureDesc& desc) override;
		virtual Ptr<IRhiBindlessHandle>	createTextureBindlessHandle(IRhiTexture* texture, bool isCubeMap = false) override;
		virtual Ptr<IRhiSampler>				createSampler(const RhiStaticSamplerDesc& desc) override;
		virtual Ptr<IRhiFence>					createFence(const RhiFenceDesc& desc) override;

	public:
		virtual Ptr<IRhiPipelineObject>			createGraphicsPipeline(
			const PipelineTemplate& pipelineTemplate
			, const ShaderCache& shaderCache
			, const RhiRasterizerState& rasterizerState
			, const RhiBlendState& blendState
			, const RhiDepthStencilState& depthStencilState
			, const RhiInputLayoutState& inputLayoutState
			, const RhiRenderTargetState& renderTargetState
		) override;

		virtual Ptr<IRhiPipelineObject>		createComputePipeline(
			const PipelineTemplate& pipelineTemplate
			, const ShaderCache& shaderCache
		) override;

	public:
		virtual void allocateMemoryHeap() override;
	};
}
