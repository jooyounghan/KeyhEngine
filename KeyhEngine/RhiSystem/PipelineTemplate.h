#pragma once
#include "RhiEnum.h"

namespace keyh
{

	class REFLECTIVE(PipelineTemplate)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplate)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		ERhiPipelineType _type = ERhiPipelineType::Graphics;

		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderRegistry")
		FlyweightStringA _shaderRegistryName;

		KEYH_REFLECT_PROPERTY(PropertyName = "RasterizerState")
		FlyweightStringA _rasterizerStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetState")
		FlyweightStringA _renderTargetStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "BlendState")
		FlyweightStringA _blendStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilState")
		FlyweightStringA _depthStencilStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "InputLayout")
		FlyweightStringA _inputLayoutName;

		KEYH_REFLECT_PROPERTY(PropertyName = "Topology")
		EPrimitiveTopologyType _primitiveTopologyType;

		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineResourceLayout")
		FlyweightStringA _pipelineResourceLayoutName;

	public:
		inline ERhiPipelineType			getType() const { return _type; }
		inline const FlyweightStringA&	getShaderRegistryName() const { return _shaderRegistryName; }
		inline const FlyweightStringA&	getRasterizerStateName() const { return _rasterizerStateName; }
		inline const FlyweightStringA&	getRenderTargetStateName() const { return _renderTargetStateName; }
		inline const FlyweightStringA&	getBlendStateName() const { return _blendStateName; }
		inline const FlyweightStringA&	getDepthStencilStateName() const { return _depthStencilStateName; }
		inline const FlyweightStringA&	getInputLayoutName() const { return _inputLayoutName; }
		inline EPrimitiveTopologyType	getPrimitiveTopologyType() const { return _primitiveTopologyType; }
		inline const FlyweightStringA& getPipelineResourceLayoutName() const { return _pipelineResourceLayoutName; }
	};
}

#include "generated/PipelineTemplate.reflect_generated.inl"
