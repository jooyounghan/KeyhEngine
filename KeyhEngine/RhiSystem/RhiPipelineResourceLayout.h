#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiBuffer;
	class ShaderCache;

	struct REFLECTIVE(RhiPushConstantRange)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiPushConstantRange)

		KEYH_REFLECT_PROPERTY(PropertyName = "Slot")
		uint32 _slot = kInvalidUint32;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderStage")
		EShaderStage _shaderStage = EShaderStage::Count;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderRegister")
		uint32 _shaderRegister = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "RegisterSpace")
		uint32 _registerSpace = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "ValueCount")
		uint32 _valueCount = 0;

		bool isValid() const;
		bool validate(const void* data, uint32 sizeInBytes) const;
	};

	struct REFLECTIVE(RhiPipelineResourceBinding)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiPipelineResourceBinding)

		KEYH_REFLECT_PROPERTY(PropertyName = "Slot")
		uint32 _slot = kInvalidUint32;
		KEYH_REFLECT_PROPERTY(PropertyName = "DescriptorType")
		EDescriptorType _descriptorType = EDescriptorType::Count;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderStage")
		EShaderStage _shaderStage = EShaderStage::Count;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderRegister")
		uint32 _shaderRegister = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "RegisterSpace")
		uint32 _registerSpace = 0;

		bool isValid() const;
		bool validate(const IRhiBuffer* buffer, uint64 offsetInBytes) const;
	};

	class REFLECTIVE(RhiPipelineResourceLayout)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiPipelineResourceLayout)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Bindings")
		Vector<RhiPipelineResourceBinding> _bindings;
		KEYH_REFLECT_PROPERTY(PropertyName = "PushConstantRanges")
		Vector<RhiPushConstantRange> _pushConstantRanges;

	private:
		bool containsSlot(uint32 slot) const;


	public:
		void addBinding(const RhiPipelineResourceBinding& binding);
		void addPushConstantRange(const RhiPushConstantRange& range);
		bool validate() const;
		bool validateShaderBindings(const ShaderCache& shaderCache) const;
		const RhiPipelineResourceBinding* getBinding(uint32 slot) const;
		const RhiPushConstantRange* getPushConstantRange(uint32 slot) const;
		const Vector<RhiPipelineResourceBinding>& getBindings() const { return _bindings; }
		const Vector<RhiPushConstantRange>& getPushConstantRanges() const { return _pushConstantRanges; }
		bool isEmpty() const { return _bindings.empty() && _pushConstantRanges.empty(); }
	};
}

#include "generated/RhiPipelineResourceLayout.reflect_generated.inl"
