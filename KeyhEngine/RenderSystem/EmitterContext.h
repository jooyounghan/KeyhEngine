#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class Emitter;

	class EmitterContext
	{
	public:
		EmitterContext();
		~EmitterContext() = default;

	private:
		Mutex _mutex;

	private:
		Queue<uint32>	_emitterIndexQueue;
		const Emitter*	_gpuEmitters[kMaxEmitterCount] = { nullptr };

	public:
		void allocateEmitter(Emitter* emitter);
		void deallocateEmitter(Emitter* emitter);
	};

}

