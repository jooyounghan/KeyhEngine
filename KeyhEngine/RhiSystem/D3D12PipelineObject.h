#pragma once
#include "IRhiPipelineObject.h"

namespace keyh
{
	class PipelineTemplate;
	class ShaderCache;

	class D3D12PipelineObject : public IRhiPipelineObject
	{
	public:
		explicit D3D12PipelineObject(
			ERhiPipelineType type
			, const ShaderCache& shaderCache
			, const RhiPipelineResourceLayout* pipelineResourceLayout
			, ID3D12RootSignature* rootSignature
			, Microsoft::WRL::ComPtr<ID3D12PipelineState>&& pipelineState
		);
		~D3D12PipelineObject() override = default;

	public:
		inline ID3D12PipelineState* getNativePipelineState() const { return _pipelineState.Get(); }
		inline ID3D12RootSignature* getNativeRootSignature() const { return _rootSignature; }

	private:
		ID3D12RootSignature* _rootSignature;

	private:
		Microsoft::WRL::ComPtr<ID3D12PipelineState> _pipelineState;
	};
}
