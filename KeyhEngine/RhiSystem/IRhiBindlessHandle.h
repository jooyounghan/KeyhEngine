#pragma once

namespace keyh
{
	class IRhiBindlessHandle
	{
	public:
		virtual ~IRhiBindlessHandle() = default;

	public:
		inline uint32 getBindlessDescriptorIndex() const { return _descriptorIndex; }

	protected:
		uint32 _descriptorIndex = kInvalidUint32;
	};
}
