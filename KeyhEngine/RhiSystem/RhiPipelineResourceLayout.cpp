#include "RhiSystemPch.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	bool RhiPipelineResourceLayout::containsSlot(uint32 slot) const
	{
		for (const RhiPushConstantRange& range : _pushConstantRanges)
		{
			if (range._slot == slot)
				return true;
		}
		for (const RhiPipelineResourceBinding& binding : _bindings)
		{
			if (binding._slot == slot)
				return true;
		}
		return false;
	}

	void RhiPipelineResourceLayout::addBinding(const RhiPipelineResourceBinding& binding)
	{
		if (binding._slot == kInvalidUint32
			|| static_cast<uint8>(binding._shaderStage) >= static_cast<uint8>(EShaderStage::Count)
			|| (binding._descriptorType != EDescriptorType::UniformBuffer
			&& binding._descriptorType != EDescriptorType::StorageBufferReadOnly
			&& binding._descriptorType != EDescriptorType::StorageBufferReadWrite)
		)
		{
			KEYH_ASSERT(false, "A pipeline resource binding requires a valid slot, shader stage, and one buffer descriptor.");
			return;
		}
		if (containsSlot(binding._slot))
		{
			KEYH_ASSERT(false, "Each pipeline resource slot can be declared only once.");
			return;
		}
		_bindings.push_back(binding);
	}

	void RhiPipelineResourceLayout::addPushConstantRange(const RhiPushConstantRange& range)
	{
		if (range._slot == kInvalidUint32
			|| static_cast<uint8>(range._shaderStage) >= static_cast<uint8>(EShaderStage::Count) 
			|| range._valueCount == 0
		)
		{
			KEYH_ASSERT(false, "A push constant range requires a valid slot, shader stage, and at least one 32-bit value.");
			return;
		}
		if (containsSlot(range._slot))
		{
			KEYH_ASSERT(false, "Each pipeline resource slot can be declared only once.");
			return;
		}
		_pushConstantRanges.push_back(range);
	}
}
