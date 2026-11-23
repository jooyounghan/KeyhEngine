#include "RenderSystemPch.h"
#include "EmitterContext.h"

#include "Emitter.h"

namespace keyh
{
	EmitterContext::EmitterContext()
	{
		_emitterIndexQueue.reserve(kMaxEmitterCount);
		for (uint32 i = 0; i < kMaxEmitterCount; ++i)
		{
			_emitterIndexQueue.push(i);
		}
	}

	void EmitterContext::allocateEmitter(Emitter* emitter)
	{
		uint32 emitterIndex = kInvalidUint32;

		{
			LockGuard lock(_mutex);
			KEYH_ASSERT(_emitterIndexQueue.size() > 0, "Maximum emitter count exceeded.");
			emitterIndex = _emitterIndexQueue.back();
			_emitterIndexQueue.pop();
		}
		_gpuEmitters[emitterIndex] = emitter;
		emitter->_allocatedEmitterIndex = emitterIndex;
	}

	void EmitterContext::deallocateEmitter(Emitter* emitter)
	{
		uint32 emitterIndex = emitter->_allocatedEmitterIndex;
		KEYH_ASSERT(emitterIndex != kInvalidUint32, "Emitter is not allocated.");
		{
			LockGuard lock(_mutex);
			_emitterIndexQueue.push(emitterIndex);
		}
		_gpuEmitters[emitterIndex] = nullptr;
		emitter->_allocatedEmitterIndex = kInvalidUint32;
	}
}