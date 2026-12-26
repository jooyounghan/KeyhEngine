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
	public:
		EffectContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);
		~EffectContext();

	#if defined KEYH_DEV
		// Particle positions use world space; the debug offset/half size use clip-space coordinates.
		void drawDebugParticles(
			IRhiCommandList* commandList
			, const EmitterContext& emitterContext
			, const Matrix& viewProjection
			, const float4& centerAndHalfSize
		);
	#endif

	private:
		IRhiDevice*			_rhiDevice = nullptr;
	#if defined KEYH_DEV
		Ptr<EffectDebugger> _effectDebugger;
	#endif
	};
}

