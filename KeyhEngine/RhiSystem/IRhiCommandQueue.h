#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiDevice;

	class IRhiCommandQueue
	{
	public:
		IRhiCommandQueue();
		virtual ~IRhiCommandQueue() = default;

	public:
		virtual void executeCommandLists() = 0;
	};
}
