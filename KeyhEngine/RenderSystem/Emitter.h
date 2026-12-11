#pragma once

namespace keyh
{
	class EmitterData;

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
		DeallocateSafeIndexHandle	_emitterIndex;
		uint16						_emitterBlockDataIndex = kInvalidUint16;

	public:
		inline bool isAllocated() const { return _emitterIndex.getIndex() != kInvalidUint32; }

	private:
		const EmitterData*	_emitterData = nullptr;
		Ptr<EmitterData>	_overrideEmitterData;
		
	public:
		inline const EmitterData* getEmitterData() const { return _emitterStatus._isOverride ? _overrideEmitterData.get() : _emitterData; }

	private:
		FlyweightStringA _simulationMaterialName;
		FlyweightStringA _renderMaterialName;

	private:
		uint32 _emitterRandomSeed;

	public:
		inline uint32 getEmitterRandomSeed() const { return _emitterRandomSeed; }

	public:
		inline const FlyweightStringA& getSimulationMaterialName() const { return _simulationMaterialName; }
		inline const FlyweightStringA& getRenderMaterialName() const { return _renderMaterialName; }
	};
}

