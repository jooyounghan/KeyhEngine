#include "RhiSystemPch.h"
#include "D3D12PipelineObject.h"

namespace keyh
{
	D3D12PipelineObject::D3D12PipelineObject(
		ERhiPipelineType type
		, const ShaderCache& shaderCache
		, ID3D12RootSignature* rootSignature
		, Microsoft::WRL::ComPtr<ID3D12PipelineState>&& pipelineState
	)
		: IRhiPipelineObject(type, shaderCache)
		, _rootSignature(rootSignature)
		, _pipelineState(keyh::move(pipelineState))
	{
	}
}
