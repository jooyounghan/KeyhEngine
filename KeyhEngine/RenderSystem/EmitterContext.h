#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class Emitter;

	class EmitterContext
	{
	public:
		EmitterContext();
		~EmitterContext();

	private:
		Mutex _mutex;

	private:
		Queue<uint32>	_emitterIndexQueue;
		Vector<Emitter>	_gpuEmitters;

	public:
		Emitter* allocateEmitter();
		void deallocateEmitter(Emitter* emitter);

	public:
		inline const Vector<Emitter>& getGpuEmitters() const { return _gpuEmitters; }
	};

}

