#pragma once
#include "EffectEnum.h"

namespace keyh
{
	class REFLECTIVE(EmitterSpawnData)
	{
		KEYH_REFLECT_DECLARE_BODY(EmitterSpawnData)

	REFLECT_PRIVATE :
		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeType")
		EmitterSpawnVolumeType _spawnVolumeType = EmitterSpawnVolumeType::Sphere;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeParams")
		float4 _spawnVolumeParams = float4(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "ParticleLifeTime")
		half2 _particleLifeTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnTime")
		half2 _spawnTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "LoopTime")
		uint8 _loopTime = 0;

	public:
		inline bool isInfiniteParticle() const { return _particleLifeTimeRange._x == half::Zero && _particleLifeTimeRange._y == half::Zero; }
		inline bool isInfiniteLoop() const { return _loopTime == 0; }
	};

	class REFLECTIVE(EmitterData)
	{
		KEYH_REFLECT_DECLARE_BODY(EmitterData)

	public:
		~EmitterData();

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY();
		EmitterSpawnData _emitterSpawnData;
	};
}

#include "generated/EmitterData.reflect_generated.inl"
