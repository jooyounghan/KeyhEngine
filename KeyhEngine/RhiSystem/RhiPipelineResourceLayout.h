#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct RhiPipelineResourceBinding
	{
		EDescriptorType _descriptorType = EDescriptorType::Count;
		EShaderStage _shaderStage = EShaderStage::Count;
		uint32 _shaderRegister = 0;
		uint32 _registerSpace = 0;
		uint32 _bindCount = 0;
	};

	class RhiPipelineResourceLayout
	{
	private:
		Vector<RhiPipelineResourceBinding> _bindings;

	public:
		void addBinding(const RhiPipelineResourceBinding& binding);
		const Vector<RhiPipelineResourceBinding>& getBindings() const { return _bindings; }
		bool isEmpty() const { return _bindings.empty(); }
	};
}
