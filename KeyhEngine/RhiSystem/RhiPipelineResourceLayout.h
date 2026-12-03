#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct RhiPushConstantRange
	{
		uint32 _slot = kInvalidUint32;
		EShaderStage _shaderStage = EShaderStage::Count;
		uint32 _shaderRegister = 0;
		uint32 _registerSpace = 0;
		uint32 _valueCount = 0;
	};

	struct RhiPipelineResourceBinding
	{
		uint32 _slot = kInvalidUint32;
		EDescriptorType _descriptorType = EDescriptorType::Count;
		EShaderStage _shaderStage = EShaderStage::Count;
		uint32 _shaderRegister = 0;
		uint32 _registerSpace = 0;
	};

	class RhiPipelineResourceLayout
	{
	private:
		Vector<RhiPipelineResourceBinding> _bindings;
		Vector<RhiPushConstantRange> _pushConstantRanges;
		bool containsSlot(uint32 slot) const;

	public:
		void addBinding(const RhiPipelineResourceBinding& binding);
		void addPushConstantRange(const RhiPushConstantRange& range);
		const Vector<RhiPipelineResourceBinding>& getBindings() const { return _bindings; }
		const Vector<RhiPushConstantRange>& getPushConstantRanges() const { return _pushConstantRanges; }
		bool isEmpty() const { return _bindings.empty() && _pushConstantRanges.empty(); }
	};
}
