#pragma once
#include "EffectEnum.h"

namespace keyh
{
	class Material;
	
	class REFLECTIVE(EmitterSpawnData)
	{
		friend class EffectContext;

		KEYH_REFLECT_DECLARE_BODY(EmitterSpawnData)

	REFLECT_PRIVATE :
		KEYH_REFLECT_PROPERTY(PropertyName = "ParticleLifeTime")
		half2 _particleLifeTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnTime")
		half2 _spawnTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "LoopTime")
		uint8 _loopTime = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeType")
		EmitterSpawnVolumeType _spawnVolumeType = EmitterSpawnVolumeType::Sphere;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeParams")
		float4 _spawnVolumeParams = float4(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnType")
		EmitterSpawnType _spawnType = EmitterSpawnType::Quad;

	public:
		inline bool isInfiniteParticle() const { return _particleLifeTimeRange._x == half::Zero && _particleLifeTimeRange._y == half::Zero; }
		inline bool isInfiniteLoop() const { return _loopTime == 0; }
	};

	class REFLECTIVE(EmitterData)
	{
		friend class EffectContext;
		friend class EmitterResourceManager;

		KEYH_REFLECT_DECLARE_BODY(EmitterData)

	public:
		~EmitterData();

	public:
		REMOVE_COPY(EmitterData);
		DEFAULT_MOVE(EmitterData);

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY();
		EmitterSpawnData _emitterSpawnData;	

	private:
		SafeIndexHandle _emitterDataIndex;

	public:
		inline const SafeIndexHandle& getEmitterDataIndex() const { return _emitterDataIndex; }

	//private:
	//	Ptr<Material> _simulationMaterial;
	//	Ptr<Material> _renderMaterial;

	//public:
	//	inline Material* getSimulationMaterial() const { return _simulationMaterial.get(); }
	//	inline Material* getRenderMaterial() const { return _renderMaterial.get(); }
	};
}

#include "generated/EmitterData.reflect_generated.inl"
