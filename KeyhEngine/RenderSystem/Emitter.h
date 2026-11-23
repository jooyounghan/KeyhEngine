#pragma once

namespace keyh
{
	class EmitterData;

	class Emitter
	{
		friend class EmitterContext;

	public:
		Emitter() = default;
		~Emitter() = default;

	private:
		uint32				_allocatedEmitterIndex = kInvalidUint32;
		const EmitterData*	_emitterData = nullptr;

	public:
		inline const EmitterData* getEmitterData() const { return _emitterData; }


	};
}

