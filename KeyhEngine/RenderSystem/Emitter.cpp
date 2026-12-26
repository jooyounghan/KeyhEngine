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

	EmitterCommandKey Emitter::getSimulationCommandKey() const
	{
		const EmitterData* data = getEmitterData();
		const Material* simulationMaterial = data->getSimulationMaterial();
		return simulationMaterial->getMaterialKey();
	}

	EmitterCommandKey Emitter::getRenderCommandKey() const
	{
		const EmitterData* data = getEmitterData();
		const Material* renderMaterial = data->getRenderMaterial();
		const EmitterGeometryType geometryType = data->getEmitterSpawnData().getGeometryType();
		return buildRenderCommandKey(renderMaterial, geometryType);
	}

	EmitterCommandKey Emitter::buildRenderCommandKey(const Material* renderMaterial, EmitterGeometryType geometryType)
	{
		const EmitterCommandKey materialId = HashUtil::foldHash(renderMaterial->getMaterialKey());
		const uint8 geometry = static_cast<uint8>(geometryType);
		KEYH_ASSERT_DEV(geometry <= 0xF, "Render geometry type must fit four bits.");
		return (materialId << 32) | (geometry & 0xF);
	}

	EmitterGeometryType Emitter::getRenderGeometryType(EmitterCommandKey key)
	{
		return static_cast<EmitterGeometryType>(key & 0xF);
	}
}
