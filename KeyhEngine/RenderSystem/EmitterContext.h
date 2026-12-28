#pragma once
#include "EffectConstants.h"

namespace keyh
{
    class Emitter;
    class EmitterData;
	class RhiSamplerManager;

    struct ALIGNAS_CACHELINE EmitterEntry
    {
		const EmitterData*  _emitterData = nullptr;
		Vector<Emitter*>    _emitterList;
		bool 			    _isInitialized = false;
    };

	struct ALIGNAS_CACHELINE EmitterMaterialEntry
	{
		FlyweightStringA _materialName;
		uint32 _emitterCount = 0;
	};

    using EmitterEntryList = StaticArray<EmitterEntry, kMaxEmitterDataCount>;
	using EmitterMaterialGroupMap = HashMap<EmitterCommandKey, EmitterMaterialEntry>;

	struct ALIGNAS_CACHELINE EmitterMaterialGroupShard
	{
		Mutex _mutex;
		EmitterMaterialGroupMap _groups;
	};
	using EmitterMaterialGroupShardList = StaticArray<EmitterMaterialGroupShard, kEmitterEntryMutexCount>;

    using MutexList = StaticArray<Mutex, kEmitterEntryMutexCount>;

    class EmitterContext
    {
    public:
        EmitterContext(
            IRhiDevice* rhiDevice
            , RhiUploadManager* uploadManager
            , const RhiPipelineManager* pipelineManager
            , const RhiSamplerManager* samplerManager
        );
        ~EmitterContext();

    private:
        EmitterEntryList     _emitterEntryList;
		MutexList			 _emitterEntryMutexList;

    private:
        EmitterMaterialGroupShardList _simulationGroupShards;
        EmitterMaterialGroupShardList _renderGroupShards;

    public:
		void registerEmitter(Emitter* emitter);
		void unregisterEmitter(Emitter* emitter);

    private:
		RhiAsyncBuffer              _emitterConstantDataBuffer;
		EmitterConstantData         _emitterConstantData[kMaxEmitterDataCount];

		RhiAsyncBuffer              _emitterConstantRenderDataBuffer;
		EmitterConstantRenderData   _emitterConstantRenderData[kMaxEmitterDataCount];
        
        RhiAsyncBuffer              _emitterBlockBuffer;
		EmitterBlockData            _emitterBlockData[kMaxEmitterCount];

    private:
        Ptr<IRhiBuffer>	_particleBlockBuffer;
        Ptr<IRhiBuffer>	_particleBlockBufferPrev;

    private:
        Ptr<IRhiBuffer> _effectCounterBuffer;

    private:
        Ptr<IRhiBuffer> _simulationWorkListBuffer;
        Ptr<IRhiBuffer> _simulationMaterialWorkListRangeBuffer;
		Ptr<IRhiBuffer> _renderWorkListBuffer;
		Ptr<IRhiBuffer> _renderMaterialWorkListRangeBuffer;

    private:
		RhiIndexBuffer _quadIndexBuffer;

    private:
        Ptr<IRhiBuffer> _particleDataBuffer;
		Ptr<IRhiBuffer> _particleDataBufferPrev;

    public:
		void updateEmitterBlockBuffer();

    public:
        void updateParticleBlockGpu(IRhiCommandList* commandList);

    public:
        void simulateParticleBlocks(IRhiCommandList* commandList, float deltaTime);
		void renderParticleBlocks(IRhiCommandList* commandList, const Matrix& viewProjection);
		bool bindParticleGeometry(IRhiCommandList* commandList, EmitterGeometryType geometryType) const;

    private:
        bool generateSimulationCommands(IRhiCommandList* commandList, EmitterCommandKey simulationKey, uint32 workListRangeIndex);
		bool generateRenderCommands(IRhiCommandList* commandList, EmitterCommandKey renderKey, uint32 workListRangeIndex);

    public:
		void swapBuffers();

    public:
		inline IRhiBuffer* getEmitterConstantDataBuffer() const { return _emitterConstantDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterConstantRenderDataBuffer() const { return _emitterConstantRenderDataBuffer.getBuffer(); }
		inline IRhiBuffer* getEmitterBlockDataBuffer() const { return _emitterBlockBuffer.getBuffer(); }
		inline IRhiBuffer* getParticleDataBuffer() const { return _particleDataBuffer.get(); }
		inline IRhiBuffer* getEffectCounterBuffer() const { return _effectCounterBuffer.get(); }
		inline IRhiBuffer* getParticleBlockDataBuffer() const { return _particleBlockBuffer.get(); }
		inline IRhiBuffer* getParticleBlockDataBufferPrev() const { return _particleBlockBufferPrev.get(); }

    private:
        const RhiPipelineManager* _pipelineManager = nullptr;
        const RhiSamplerManager* _samplerManager = nullptr;
    };

}
