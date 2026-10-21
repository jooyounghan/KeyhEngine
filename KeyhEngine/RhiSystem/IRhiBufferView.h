#pragma once

#include "RhiEnum.h"

namespace keyh
{
	class IRhiBufferView
	{
	public:
		virtual ~IRhiBufferView() = default;

	public:
		virtual uint32 getBindlessDescriptorIndex() const = 0;
	};
}
