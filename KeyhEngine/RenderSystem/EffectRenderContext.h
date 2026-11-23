#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class Emitter;
	class EmitterData;

	class EmitterContext
	{
	public:
		EmitterContext() = default;
		~EmitterContext() = default;

	private:
		Mutex _mutex;

	private:
		Queue<uint32>	_emitterIndexQueue;
		const Emitter*	_gpuEmitters[kMaxEmitterCount] = { nullptr };

	public:
		void allocateEmitter(Emitter* emitter);
		void deallocateEmitter(const Emitter* emitter);
	};

	class EffectRenderContext
	{
	public:
		EffectRenderContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
		);
		~EffectRenderContext() = default;

	private:
		RhiAsyncBindlessBuffer	_emitterBuffer;
		GpuEmitterData			_emitterBufferData[kMaxEmitterCount];

	private:
		Ptr<IRhiBuffer>			_particleBuffer;
		GpuParticleData			_particleBufferData[kMaxParticleCount];

	private:
		Vector<RhiVertexBuffer>	_quadVertexBuffers;
		RhiIndexBuffer			_quadIndexBuffer;

	private:
		Ptr<IRhiBuffer>	_indirectRenderCommandBuffer;
		Ptr<IRhiBuffer> _indirectSimulationCommandBuffer;

	private:
		IRhiDevice*			_rhiDevice = nullptr;

	public:
		inline IRhiBuffer* getEmitterBuffer() const { return _emitterBuffer.getResource(); }
		inline IRhiBuffer* getParticleBuffer() const { return _particleBuffer.get(); }

	public:
		inline IRhiBuffer* getIndirectRenderCommandBuffer() const { return _indirectRenderCommandBuffer.get(); }
		inline IRhiBuffer* getIndirectSimulationCommandBuffer() const { return _indirectSimulationCommandBuffer.get(); }

	public:
		void updateEmitterBufferData(const Emitter* emitter, const uint32 emitterIndex);

	public:
		void generateIndirectSimulationCommand();
		void generateIndirectRenderCommand();

	public:
		
	};
}

