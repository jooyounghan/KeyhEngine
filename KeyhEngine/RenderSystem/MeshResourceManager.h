#pragma once
#include "MeshTag.h"

namespace keyh
{
	struct ResourceEntry
	{
		enum class State { Loading, Complete, Failed };

		State	_state = State::Loading;
		uint32	_userCount = 0;
		uint64	_expireTime = 0;
		ConditionalVariable _completed;
	};


	using MeshID = ResourceID<MeshTag>;
	class MeshResourceManager
	{
	public:

	};
}

