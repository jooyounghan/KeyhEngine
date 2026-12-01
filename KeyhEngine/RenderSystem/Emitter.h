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
		uint32 _emitterIndex = kInvalidUint32;
		uint16 _spawnPointOffset = kInvalidUint16;
		uint16 _spawnPointCount = kInvalidUint16;

	private:
		const EmitterData*	_emitterData = nullptr;

	public:
		inline bool isValid() const { return _emitterIndex != kInvalidUint32; }
		inline const EmitterData* getEmitterData() const { return _emitterData; }

	private:
		FlyweightStringA _simulationMaterialName;
		FlyweightStringA _renderMaterialName;

	public:
		inline const FlyweightStringA& getSimulationMaterialName() const { return _simulationMaterialName; }
		inline const FlyweightStringA& getRenderMaterialName() const { return _renderMaterialName; }

	};
}

