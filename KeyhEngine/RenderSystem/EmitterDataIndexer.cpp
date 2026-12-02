#include "RenderSystemPch.h"
#include "EmitterDataIndexer.h"

#include "EffectConstants.h"
#include "EmitterData.h"

namespace keyh
{
	EmitterDataIndexer::EmitterDataIndexer()
	{
		_emitterDataIndexQueue.reserve(kMaxEmitterDataCount);
		for (uint32 i = 0; i < kMaxEmitterDataCount; ++i)
		{
			_emitterDataIndexQueue.push(i);
		}
	}

	void EmitterDataIndexer::allocateEmitterData(EmitterData * emitterData)
	{
		LockGuard lock(_mutex);
		if (emitterData->_emitterDataIndex != kInvalidUint32)
		{
			KEYH_ASSERT_DEV(false, "EmitterData is already allocated.");
			return;
		}

		uint32 emitterIndex = kInvalidUint32;

		KEYH_ASSERT(_emitterDataIndexQueue.size() > 0, "Maximum emitter count exceeded.");
		emitterIndex = _emitterDataIndexQueue.front();
		emitterData->_emitterDataIndex = emitterIndex;
		_emitterDataIndexQueue.pop();
	}

	void EmitterDataIndexer::deallocateEmitterData(EmitterData * emitterData)
	{
		LockGuard lock(_mutex);

		uint32 emitterIndex = emitterData->_emitterDataIndex;
		if (emitterIndex == kInvalidUint32)
		{
			KEYH_ASSERT_DEV(false, "EmitterData is not allocated.");
			return;
		}

		_emitterDataIndexQueue.push(emitterIndex);
		emitterData->_emitterDataIndex = kInvalidUint32;
	}
}
