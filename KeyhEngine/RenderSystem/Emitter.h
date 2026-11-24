#pragma once

namespace keyh
{
	class EmitterData;

	class Emitter
	{
		friend class EmitterContext;

	private:
		explicit Emitter(const uint32 emitterIndex);

	public:
		~Emitter() = default;

	private:
		uint32 _emitterIndex = kInvalidUint32;
		const EmitterData*	_emitterData = nullptr;

	public:
		inline uint32 getEmitterIndex() const { return _emitterIndex; }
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

