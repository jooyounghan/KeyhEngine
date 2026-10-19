#include "RhiSystemPch.h"
#include "RhiShaderReflectLayout.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiShaderResourceBinding)
	KEYH_REFLECT_DEFINE_BODY(RhiShaderReflectLayout)

	void RhiShaderReflectLayout::addBinding(const RhiShaderResourceBinding& binding)
	{
		_bindings.push_back(binding);
	}

	bool RhiShaderReflectLayout::containsBinding(EDescriptorType descriptorType, uint32 shaderRegister, uint32 registerSpace) const
	{
		for (const RhiShaderResourceBinding& binding : _bindings)
		{
			if (binding._descriptorType == descriptorType
				&& binding._registerSpace == registerSpace
				&& shaderRegister >= binding._shaderRegister
				&& shaderRegister - binding._shaderRegister < binding._bindCount)
				return true;
		}
		return false;
	}

}

#include "generated/RhiShaderReflectLayout.reflect_generated.cpp.inl"
