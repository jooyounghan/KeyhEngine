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
		struct
		{
			bool _isOverride : 1 = false;
			bool : 7;
		} _emitterStatus;

	private:
		uint16 _emitterBlockIndex = kInvalidUint16;

	private:
		const EmitterData*	_emitterData = nullptr;

	private:
		Ptr<EmitterData>	_overrideEmitterData;

	public:
		inline const float3& getPosition() const { return float3::Zero; }
		inline const float3& getRotation() const { return float3::Zero; }
		inline const float3& getScale() const { return float3::One; }
		inline float getSpawnRatio() const { return 0.f; }

		inline const EmitterData* getEmitterData() const { return _emitterStatus._isOverride ? _overrideEmitterData.get() : _emitterData; }


	private:
		FlyweightStringA _simulationMaterialName;
		FlyweightStringA _renderMaterialName;

	public:
		inline const FlyweightStringA& getSimulationMaterialName() const { return _simulationMaterialName; }
		inline const FlyweightStringA& getRenderMaterialName() const { return _renderMaterialName; }

	};
}

