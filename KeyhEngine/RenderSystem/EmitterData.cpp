#include "RenderSystemPch.h"
#include "EmitterData.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(EmitterSpawnData);
	KEYH_REFLECT_DEFINE_BODY(EmitterTextureData);
	KEYH_REFLECT_DEFINE_BODY(EmitterRenderData);
	KEYH_REFLECT_DEFINE_BODY(EmitterData);

	uint32 EmitterSpawnData::calcLimitParticleCount() const
	{
		const float spawnCount = half::toFloat(_spawnCountRange._y);
		if (spawnCount <= 0.f)
			return 0;

		const float particleLifeTime = half::toFloat(_particleLifeTimeRange._y);
		const float spawnTime = half::toFloat(_spawnTimeRange._y);
		const float spawnTerm = half::toFloat(_spawnTermRange._x);
		const float spawnDelay = half::toFloat(_spawnDelayRange._x);
		const float loopCount = static_cast<float>(_loopCount);

		const float spawnInterval = spawnTerm + spawnDelay;
		const float firstSpawnTime = _isFirstSpawnDelayed ? spawnDelay : 0.f;

		const bool infiniteParticle = isInfiniteParticle();
		const bool infiniteLoop = isInfiniteLoop();
		if (infiniteParticle && infiniteLoop)
		{
			KEYH_ASSERT(false, "Infinite particle and infinite loop are not supported.");
			return 0;
		}

		if (spawnInterval <= 0.f)
			return 0;

		float totalSpawnBatchCount = 0.f;
		if (infiniteLoop)
		{
			totalSpawnBatchCount = static_cast<float>(kInvalidUint32);
		}
		else
		{
			const float totalSpawnTime = spawnTime * loopCount;
			if (firstSpawnTime > totalSpawnTime)
				return 0;

			totalSpawnBatchCount = MathUtil::floor((totalSpawnTime - firstSpawnTime) / spawnInterval) + 1.f;
		}

		float maxSpawnBatchCount = totalSpawnBatchCount;
		if (infiniteParticle == false)
			maxSpawnBatchCount = MathUtil::min(maxSpawnBatchCount, MathUtil::ceil(particleLifeTime / spawnInterval));

		const float limitParticleCount = spawnCount * maxSpawnBatchCount;
		if (limitParticleCount >= static_cast<float>(kInvalidUint32))
			return kInvalidUint32;

		return static_cast<uint32>(limitParticleCount);
	}

	void EmitterData::setSimulationMaterial(Ptr<Material> material)
	{
		_simulationMaterial = keyh::move(material);
	}

	void EmitterData::setRenderMaterial(Ptr<Material> material)
	{
		_renderMaterial = keyh::move(material);
	}

	EmitterData::~EmitterData()
	{}
}
#include "generated/EmitterData.reflect_generated.cpp.inl"
