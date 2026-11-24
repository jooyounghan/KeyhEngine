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

		_gpuEmitters.reserve(kMaxEmitterCount);
		for (uint32 i = 0; i < kMaxEmitterCount; ++i)
		{
			_gpuEmitters.emplace_back(kInvalidUint32);
		}

	}

	EmitterContext::~EmitterContext()
	{}

	Emitter* EmitterContext::allocateEmitter()
	{
		uint32 emitterIndex = kInvalidUint32;

		{
			LockGuard lock(_mutex);
			KEYH_ASSERT(_emitterIndexQueue.size() > 0, "Maximum emitter count exceeded.");
			emitterIndex = _emitterIndexQueue.back();
			_emitterIndexQueue.pop();
		}
		Emitter* emitter = &_gpuEmitters[emitterIndex];
		emitter->_emitterIndex = emitterIndex;
		return emitter;
	}

	void EmitterContext::deallocateEmitter(Emitter* emitter)
	{
		uint32 emitterIndex = emitter->getEmitterIndex();
		KEYH_ASSERT(emitterIndex != kInvalidUint32, "Emitter is not allocated.");
		{
			LockGuard lock(_mutex);
			_emitterIndexQueue.push(emitterIndex);
		}
		emitter->_emitterIndex = kInvalidUint32;
	}
}