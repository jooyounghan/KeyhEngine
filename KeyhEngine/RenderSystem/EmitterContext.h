#pragma once
#include "EffectConstants.h"

namespace keyh
{
    class Emitter;
    class EmitterData;

    struct ALIGNAS_CACHELINE EmitterEntry
    {
		const EmitterData*  _emitterData = nullptr;
		Vector<Emitter*>    _emitterList;
		bool 			    _isInitialized = false;
    };

    using EmitterEntryList = StaticArray<EmitterEntry, kMaxEmitterDataCount>;
    using MutexList = StaticArray<Mutex, kEmitterEntryMutexCount>;

    class EmitterContext
    {
    public:
        EmitterContext(
            IRhiDevice* rhiDevice
            , RhiUploadManager* uploadManager
        );
        ~EmitterContext();

    private:
        EmitterEntryList     _emitterEntryList;
		MutexList			 _emitterEntryMutexList;

    public:
		void registerEmitter(Emitter* emitter);
		void unregisterEmitter(Emitter* emitter);

    private:
		RhiAsyncBuffer          _emitterConstantDataBuffer;
		EmitterConstantData     _emitterConstantData[kMaxEmitterDataCount];
        
		RhiAsyncBuffer	        _emitterSimulationDataBuffer;
		EmitterSimulationData   _emitterSimulationData[kMaxEmitterDataCount];

    private:
        RhiAsyncBuffer      _emitterBlockBuffer;
		EmitterBlockData    _emitterBlockData[kMaxEmitterCount];

    public:
		void updateEmitterBuffer();

    public:
		inline IRhiBuffer* getEmitterConstantDataBuffer() const { return _emitterConstantDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterSimulationDataBuffer() const { return _emitterSimulationDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterBlockBuffer() const { return _emitterBlockBuffer.getBuffer(); }
    };

}