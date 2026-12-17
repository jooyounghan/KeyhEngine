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

	struct ALIGNAS_CACHELINE EmitterSimulationEntry
	{
		Vector<Emitter*>    _emitterList;
	};

	struct ALIGNAS_CACHELINE EmitterRenderEntry
	{
		Vector<Emitter*>    _emitterList;
	};

    using EmitterEntryList = StaticArray<EmitterEntry, kMaxEmitterDataCount>;
	using EmitterSimulationGroupMap = HashMap<size_t, Vector<Emitter*>>;
    using EmitterRenderGroupMap = HashMap<size_t, Vector<Emitter*>>;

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

    private:
		EmitterSimulationGroupMap   _emitterSimulationGroupMap;
		EmitterRenderGroupMap       _emitterRenderGroupMap;

    private:
		DeallocateSafeIndexGenerator _emitterIndexGenerator;

    public:
		void registerEmitter(Emitter* emitter);
		void unregisterEmitter(Emitter* emitter);

    private:
		void removeEmitterFromGroup(HashMap<size_t, Vector<Emitter*>>& groupMap, size_t commandKey, Emitter* emitter);

    private:
		RhiAsyncBuffer              _emitterConstantDataBuffer;
		EmitterConstantData         _emitterConstantData[kMaxEmitterDataCount];
        
    private:
        RhiAsyncBuffer	            _emitterBlockConstantDataBuffer;
        EmitterBlockConstantData    _emitterBlockConstantData[kMaxEmitterCount];

        RhiAsyncBuffer              _emitterBlockBuffer;
		EmitterBlockData            _emitterBlockData[kMaxEmitterCount];

    private:
        Ptr<IRhiBuffer>	_particleBlockBuffer;
        Ptr<IRhiBuffer>	_particleBlockBufferPrev;

    private:
        Ptr<IRhiBuffer> _particleBlockOffsetCounterBuffer;

    private:
        Ptr<IRhiBuffer> _simulationWorkListBuffer;
		Ptr<IRhiBuffer> _renderWorkListBuffer;

    private:
        Ptr<IRhiBuffer> _commandCounterBuffer;

    public:
		void updateEmitterBuffer();

    public:
        void updateParticleBlockGpu(IRhiCommandList* commandList);
        void generateSimulationCommands(IRhiCommandList* commandList, size_t simulationKey);
    public:
		void swapBuffers();

    public:
		inline IRhiBuffer* getEmitterConstantDataBuffer() const { return _emitterConstantDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterBlockConstantDataBuffer() const { return _emitterBlockConstantDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterBlockDataBuffer() const { return _emitterBlockBuffer.getBuffer(); }
		inline IRhiBuffer* getParticleBlockDataBuffer() const { return _particleBlockBuffer.get(); }
		inline IRhiBuffer* getParticleBlockDataBufferPrev() const { return _particleBlockBufferPrev.get(); }

    private:
        RhiPipelineManager* _pipelineManager = nullptr;
    };

}