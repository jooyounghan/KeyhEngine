#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class Emitter;

	class EffectRenderContext
	{
	public:
		EffectRenderContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);
		~EffectRenderContext();

	//private:
	//	Ptr<EmitterContext> _emitterContext;


	//	// rebuild SpawnPoint and Particle buffers every frame
	//private:
	//	RhiAsyncBindlessBuffer	_spawnPointBuffer;
	//	RhiAsyncBindlessBuffer	_spawnPointBufferPrev;
	//	GpuSpawnPointData		_spawnPointBufferData[kMaxSpawnPointCount];

	//private:
	//	Ptr<IRhiBuffer>			_particleBuffer;
	//	Ptr<IRhiBuffer>			_particleBufferPrev;
	//	GpuParticleData			_particleBufferData[kMaxParticleCount];

	//private:
	//	Vector<RhiVertexBuffer>	_quadVertexBuffers;
	//	RhiIndexBuffer			_quadIndexBuffer;

	//private:
	//	Ptr<IRhiBuffer>	_indirectRenderCommandBuffer;
	//	Ptr<IRhiBuffer> _indirectSimulationCommandBuffer;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiPipelineManager* _pipelineManager = nullptr;

	//public:
	//	inline IRhiBuffer* getEmitterBuffer() const { return _emitterBuffer.getResource(); }
	//	inline IRhiBuffer* getParticleBuffer() const { return _particleBuffer.get(); }

	//public:
	//	inline IRhiBuffer* getIndirectRenderCommandBuffer() const { return _indirectRenderCommandBuffer.get(); }
	//	inline IRhiBuffer* getIndirectSimulationCommandBuffer() const { return _indirectSimulationCommandBuffer.get(); }

		
	};
}

