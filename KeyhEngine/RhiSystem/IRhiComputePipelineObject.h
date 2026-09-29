#pragma once
#include "IRhiGraphicsPipelineObject.h"

namespace keyh
{
	class IRhiPipelineLayout;

	struct REFLECTIVE(RhiComputePipelineDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiComputePipelineDesc)
		IRhiPipelineLayout* _pipelineLayout = nullptr;
		RhiShaderBytecode   _computeShader;
	};

	class REFLECTIVE_DERIVED(IRhiComputePipelineObject, IRhiPipelineObject)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(IRhiComputePipelineObject)
	public:
		IRhiComputePipelineObject(const RhiComputePipelineDesc& desc);
		virtual ~IRhiComputePipelineObject() = default;

	public:
		inline const RhiComputePipelineDesc& getDesc() const { return _desc; }
		inline IRhiPipelineLayout* getPipelineLayout() const override { return _desc._pipelineLayout; }

	protected:
		KEYH_REFLECT_PROPERTY()
		RhiComputePipelineDesc _desc;
	};
}

#include "generated/IRhiComputePipelineObject.reflect_generated.inl"
