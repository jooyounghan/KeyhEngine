#pragma once
#include "IRhiPipelineObject.h"

namespace keyh
{
	class D3D12Device;
	class PipelineTemplate;
	class ShaderCache;
	class RhiPipelineResourceLayout;

	class D3D12PipelineObject : public IRhiPipelineObject
	{
	public:
		D3D12PipelineObject(
			D3D12Device* device,
			const PipelineTemplate* pipelineTemplate,
			const ShaderCache* shaderCache,
			const RhiPipelineResourceLayout* commonPipelineResourceLayout);
		~D3D12PipelineObject() override = default;

		ERhiPipelineType getType() const override { return _type; }
		bool isValid() const override { return _rootSignature != nullptr && _pipelineState != nullptr; }
		ID3D12RootSignature* getNativeRootSignature() const { return _rootSignature.Get(); }
		ID3D12PipelineState* getNativePipelineState() const { return _pipelineState.Get(); }

	private:
		const ERhiPipelineType _type;
		Microsoft::WRL::ComPtr<ID3D12RootSignature> _rootSignature;
		Microsoft::WRL::ComPtr<ID3D12PipelineState> _pipelineState;
	};
}
