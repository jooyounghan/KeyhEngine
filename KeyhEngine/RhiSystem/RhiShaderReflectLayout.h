#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct REFLECTIVE(RhiShaderResourceBinding)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiShaderResourceBinding)
		KEYH_REFLECT_PROPERTY(PropertyName = "DescriptorType")
		EDescriptorType _descriptorType = EDescriptorType::Count;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderStage")
		EShaderStage _shaderStage = EShaderStage::Count;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderRegister")
		uint32 _shaderRegister = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "RegisterSpace")
		uint32 _registerSpace = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "BindCount")
		uint32 _bindCount = 0;
	};

	class REFLECTIVE(RhiShaderReflectLayout)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiShaderReflectLayout)
	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Bindings")
		Vector<RhiShaderResourceBinding> _bindings;

	public:
		void addBinding(const RhiShaderResourceBinding& binding);
		bool containsBinding(EDescriptorType descriptorType, uint32 shaderRegister, uint32 registerSpace = 0) const;

		const Vector<RhiShaderResourceBinding>& getBindings() const { return _bindings; }
		bool isEmpty() const { return _bindings.empty(); }
	};
}

#include "generated/RhiShaderReflectLayout.reflect_generated.inl"
