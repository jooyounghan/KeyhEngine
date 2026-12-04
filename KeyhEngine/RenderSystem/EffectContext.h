#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class EmitterContext;

	class EffectContext
	{
	public:
		EffectContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);
		~EffectContext();

	private:
		Ptr<EmitterContext> _emitterContext;

	private:
		Ptr<IRhiBuffer>	_particleDataBuffer;
		Ptr<IRhiBuffer>	_particleDataBufferPrev;

	private:
		Vector<RhiVertexBuffer>	_quadVertexBuffers;
		RhiIndexBuffer			_quadIndexBuffer;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiPipelineManager* _pipelineManager = nullptr;

	public:
		void updateParticleBlockGPU(IRhiCommandList* commandList);

	public:
		void swapBuffers();
	};
}

