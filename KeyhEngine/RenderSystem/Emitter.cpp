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
		_emitterRandomSeed = RandomUtil::generateUInt32();
	}

	void Emitter::update(const float deltaTime)
	{
		_elapsedTime += deltaTime;
	}

	EmitterMaterialKey  Emitter::getSimulationCommandKey() const
	{
		const EmitterData* data = getEmitterData();
		const Material* simulationMaterial = data->getSimulationMaterial();
		return HashUtil::foldHash(simulationMaterial->getMaterialKey());
	}

	uint32 Emitter::getRenderCommandKey() const
	{
		const EmitterData* data = getEmitterData();
		const Material* renderMaterial = data->getRenderMaterial();
		// need to combine more conditions like offscreen, blend mode, etc.
		return HashUtil::foldHash(renderMaterial->getMaterialKey());
	}
}
