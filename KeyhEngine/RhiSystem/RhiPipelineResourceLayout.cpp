#include "RhiSystemPch.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiPushConstantRange)
	KEYH_REFLECT_DEFINE_BODY(RhiPipelineResourceBinding)
	KEYH_REFLECT_DEFINE_BODY(RhiPipelineResourceLayout)

	bool RhiPushConstantRange::isValid() const
	{
		return _slot != kInvalidUint32
			&& static_cast<uint8>(_shaderStage) < static_cast<uint8>(EShaderStage::Count)
			&& _valueCount != 0;
	}

	bool RhiPipelineResourceBinding::isValid() const
	{
		return _slot != kInvalidUint32
			&& static_cast<uint8>(_shaderStage) < static_cast<uint8>(EShaderStage::Count)
			&& (_descriptorType == EDescriptorType::UniformBuffer
				|| _descriptorType == EDescriptorType::StorageBufferReadOnly
				|| _descriptorType == EDescriptorType::StorageBufferReadWrite);
	}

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
		if (binding.isValid() == false)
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
		if (range.isValid() == false)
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

	bool RhiPipelineResourceLayout::validate() const
	{
		const size_t slotCount = _bindings.size() + _pushConstantRanges.size();
		Vector<bool> occupiedSlots;
		occupiedSlots.resize(slotCount);

		for (const RhiPipelineResourceBinding& binding : _bindings)
		{
			if (binding.isValid() == false || binding._slot >= slotCount || occupiedSlots[binding._slot] != false)
				return false;
			occupiedSlots[binding._slot] = true;
		}
		for (const RhiPushConstantRange& range : _pushConstantRanges)
		{
			if (range.isValid() == false || range._slot >= slotCount || occupiedSlots[range._slot] != false)
				return false;
			occupiedSlots[range._slot] = true;
		}
		return true;
	}
}

#include "generated/RhiPipelineResourceLayout.reflect_generated.cpp.inl"
