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

	private:
		float3 _position = float3::Zero;
		float3 _rotation = float3::Zero;
		float3 _scale = float3::One;
		half _spawnRatio = half::Zero;

		float _elapsedTime = 0.f;

		struct
		{
			bool _isOverride : 1 = false;
			bool : 7;
		} _emitterStatus;

	private:
		DeallocateSafeIndexHandle	_emitterIndex;

	private:
		uint16						_emitterBlockDataIndex = kInvalidUint16;

	private:
		const EmitterData*	_emitterData = nullptr;

	private:
		Ptr<EmitterData>	_overrideEmitterData;

	public:
		inline bool isAllocated() const { return _emitterIndex.getIndex() != kInvalidUint32; }
		inline const EmitterData* getEmitterData() const { return _emitterStatus._isOverride ? _overrideEmitterData.get() : _emitterData; }

	private:
		FlyweightStringA _simulationMaterialName;
		FlyweightStringA _renderMaterialName;

	public:
		inline const FlyweightStringA& getSimulationMaterialName() const { return _simulationMaterialName; }
		inline const FlyweightStringA& getRenderMaterialName() const { return _renderMaterialName; }

	};
}

