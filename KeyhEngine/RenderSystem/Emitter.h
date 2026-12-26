#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class EmitterData;
	class Material;

	class Emitter
	{
		friend class EmitterContext;
		friend class SpawnPointContext;

	public:
		Emitter() = default;
		~Emitter() = default;

	public:
		void initialize(const EmitterData* emitterData);
		void update(const float deltaTime);

	private:
		float3	_position	= float3::Zero;
		float3	_rotation	= float3::Zero;
		float3	_scale		= float3::One;
		float	_spawnRatio	= 1.f;

	private:
		struct
		{
			bool _isOverride : 1 = false;
			bool : 7;
		} _emitterStatus;

	public:
		float _elapsedTime = 0.f;
		float _accumulatedDistance = 0.f;

	public:
		inline float getElapsedTime() const { return _elapsedTime; }
		inline float getAccumulatedDistance() const { return _accumulatedDistance; }

	private:
		uint16	_blockDataIndex = kInvalidUint16;

	private:
		const EmitterData*	_emitterData = nullptr;
		Ptr<EmitterData>	_overrideEmitterData;
		
	public:
		inline const EmitterData* getEmitterData() const { return _emitterStatus._isOverride ? _overrideEmitterData.get() : _emitterData; }

	private:
		uint32 _emitterRandomSeed;

	public:
		inline uint32 getEmitterRandomSeed() const { return _emitterRandomSeed; }

	public:
		EmitterMaterialKey getSimulationCommandKey() const;
		EmitterRenderMaterialKey getRenderCommandKey() const;

	public:
		static EmitterRenderMaterialKey buildRenderCommandKey(const Material* renderMaterial, EmitterGeometryType geometryType);
		static EmitterGeometryType getRenderGeometryType(EmitterRenderMaterialKey key);
	};
}

