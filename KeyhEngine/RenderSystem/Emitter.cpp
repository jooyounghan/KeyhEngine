#include "RenderSystemPch.h"
#include "Emitter.h"
#include "EmitterData.h"

namespace keyh
{
	void Emitter::initialize(const EmitterData* emitterData)
	{
		if (emitterData == nullptr)
		{
			KEYH_ASSERT_DEV(false, "EmitterData is null.");
			return;
		}
		_emitterData = emitterData;
	}

	void Emitter::update(const float deltaTime)
	{
		_elapsedTime += deltaTime;
	}
}

