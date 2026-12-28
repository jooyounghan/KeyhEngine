#pragma once
#include "EffectEnum.h"
#include "TextureData.h"

namespace keyh
{
	class Material;
	
	class REFLECTIVE(EmitterSpawnData)
	{
		friend class EmitterContext;

		KEYH_REFLECT_DECLARE_BODY(EmitterSpawnData)

	REFLECT_PRIVATE :
		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnCount")
		half2 _spawnCountRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "ParticleLifeTime")
		half2 _particleLifeTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnTime")
		half2 _spawnTimeRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnTerm")
		half2 _spawnTermRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "IsFirstSpawnDelayed")
		bool _isFirstSpawnDelayed = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnDelay")
		half2 _spawnDelayRange = half2(0.f);

		KEYH_REFLECT_PROPERTY(PropertyName = "LoopTime")
		uint8 _loopCount = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnType")
		EmitterSpawnType _spawnType = EmitterSpawnType::SpawnByTime;

		KEYH_REFLECT_PROPERTY(PropertyName = "GeometryType")
		EmitterGeometryType _geometryType = EmitterGeometryType::Quad;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeType")
		EmitterSpawnVolumeType _spawnVolumeType = EmitterSpawnVolumeType::Sphere;

		KEYH_REFLECT_PROPERTY(PropertyName = "SpawnVolumeParams")
		float4 _spawnVolumeParams = float4(0.f);

	public:
		inline EmitterGeometryType getGeometryType() const { return _geometryType; }

	public:
		inline bool isInfiniteParticle() const { return _particleLifeTimeRange._x == half::Zero && _particleLifeTimeRange._y == half::Zero; }
		inline bool isInfiniteLoop() const { return _loopCount == 0; }

	public:
		uint32 calcLimitParticleCount() const;

	private:
		bool _isDirty = false;

	public:
		inline bool isDirty() const { return _isDirty; }
	};

	struct REFLECTIVE(EmitterTextureData)
	{
		friend class EmitterResourceManager;

		KEYH_REFLECT_DECLARE_BODY(EmitterTextureData)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Texture")
		TextureData _textureData;

		KEYH_REFLECT_PROPERTY(PropertyName = "Columns")
		uint8 _columns = 1;

		KEYH_REFLECT_PROPERTY(PropertyName = "Rows")
		uint8 _rows = 1;

		KEYH_REFLECT_PROPERTY(PropertyName = "IsFrameBlendingEnabled")
		bool _isFrameBlendingEnabled = false;

	public:
		inline const TextureData& getTextureData() const { return _textureData; }
		inline uint8 getColumns() const { return _columns; }
		inline uint8 getRows() const { return _rows; }
		inline bool isFrameBlendingEnabled() const { return _isFrameBlendingEnabled; }
	};

	struct REFLECTIVE(EmitterRenderData)
	{
		friend class EmitterContext;
		friend class EmitterResourceManager;

		KEYH_REFLECT_DECLARE_BODY(EmitterRenderData)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "BaseTexture")
		EmitterTextureData _baseTexture;

		KEYH_REFLECT_PROPERTY(PropertyName = "BaseColor")
		sRGB _baseColor = sRGB(255, 255, 255);

		KEYH_REFLECT_PROPERTY(PropertyName = "EmissiveColor")
		sRGB _emissiveColor = sRGB(0, 0, 0);

		KEYH_REFLECT_PROPERTY(PropertyName = "EmissiveBrightness")
		float _emissiveBrightness = 1.f;

	private:
		bool _isDirty = false;

	public:
		inline const EmitterTextureData& getBaseTexture() const { return _baseTexture; }
		inline bool isDirty() const { return _isDirty; }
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
		KEYH_REFLECT_PROPERTY(PropertyName = "EmitterSpawnData");
		EmitterSpawnData _emitterSpawnData;

		KEYH_REFLECT_PROPERTY(PropertyName = "EmitterRenderData");
		EmitterRenderData _emitterRenderData;

	private:
		SafeIndexHandle _emitterDataIndex;

	public:
		inline const EmitterSpawnData& getEmitterSpawnData() const { return _emitterSpawnData; }
		inline const EmitterRenderData& getEmitterRenderData() const { return _emitterRenderData; }

	public:
		inline const SafeIndexHandle& getEmitterDataIndex() const { return _emitterDataIndex; }


	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "SimulationMaterial")
		Ptr<Material> _simulationMaterial;
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderMaterial")
		Ptr<Material> _renderMaterial;

	public:
		inline const Material* getSimulationMaterial() const { return _simulationMaterial.get(); }
		inline const Material* getRenderMaterial() const { return _renderMaterial.get(); }

	public:
		void setSimulationMaterial(Ptr<Material> material);
		void setRenderMaterial(Ptr<Material> material);
	};
}

#include "generated/EmitterData.reflect_generated.inl"
