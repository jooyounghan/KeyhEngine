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
            , RhiPipelineManager* pipelineManager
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
        
		RhiAsyncBuffer	        _emitterSpawnDataBuffer;
        EmitterSpawnData        _emitterSpawnData[kMaxEmitterDataCount];

    private:
        RhiAsyncBuffer      _emitterBlockBuffer;
		EmitterBlockData    _emitterBlockData[kMaxEmitterCount];

    private:
        Ptr<IRhiBuffer>	_particleBlockBuffer;
        Ptr<IRhiBuffer>	_particleBlockBufferPrev;

    public:
		void updateEmitterBuffer();

    public:
        void updateParticleBlockGpu(IRhiCommandList* commandList);

    public:
		void swapBuffers();

    public:
		inline IRhiBuffer* getEmitterConstantDataBuffer() const { return _emitterConstantDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterSpawnDataBuffer() const { return _emitterSpawnDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterBlockBuffer() const { return _emitterBlockBuffer.getBuffer(); }
		inline IRhiBuffer* getParticleBlockBuffer() const { return _particleBlockBuffer.get(); }
		inline IRhiBuffer* getParticleBlockBufferPrev() const { return _particleBlockBufferPrev.get(); }

    private:
        RhiPipelineManager* _pipelineManager = nullptr;
    };

}