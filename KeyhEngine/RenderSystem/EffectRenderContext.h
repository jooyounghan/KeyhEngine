#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class EmitterData;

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
		IRhiDevice*			_rhiDevice = nullptr;

	public:
		inline IRhiBuffer* getEmitterBuffer() const { return _emitterBuffer.getResource(); }
		inline IRhiBuffer* getParticleBuffer() const { return _particleBuffer.get(); }

	public:
		void updateEmitterBufferData(const EmitterData& emitterData, const uint32 emitterIndex);
	};
}

