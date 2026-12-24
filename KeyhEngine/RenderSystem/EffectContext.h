#pragma once
#include "EffectConstants.h"

namespace keyh
{
	#if defined KEYH_DEV
	class EffectDebugger;
	#endif
	class EmitterContext;

	class EffectContext
	{
	#if defined KEYH_DEV
		friend class EffectDebugger;
	#endif
	public:
		EffectContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);
		~EffectContext();

	#if defined KEYH_DEV
		// Particle positions use world space; the debug offset/half size use normalized device coordinates.
		void drawDebugParticles(
			IRhiCommandList* commandList
			, const EmitterContext& emitterContext
			, const Matrix& viewProjection
			, const float4& centerAndHalfSize
		);
	#endif

	private:
		Ptr<IRhiBuffer>	_particleDataBuffer;
		Ptr<IRhiBuffer>	_particleDataBufferPrev;

	private:
		Vector<RhiVertexBuffer>	_quadVertexBuffers;
		RhiIndexBuffer			_quadIndexBuffer;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
	#if defined KEYH_DEV
		Ptr<EffectDebugger> _effectDebugger;
	#endif
	};
}

