#include "RenderSystemPch.h"
#include "EffectContext.h"

#if defined KEYH_DEV
#include "EffectDebugger.h"
#endif

namespace keyh
{
	EffectContext::EffectContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
		: _rhiDevice(rhiDevice)
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "EffectContext requires an RHI device at construction.");
		KEYH_ASSERT(uploadManager != nullptr, "EffectContext requires an upload manager at construction.");
		KEYH_ASSERT(pipelineManager != nullptr, "EffectContext requires a pipeline manager at construction.");

#if defined KEYH_DEV
		_effectDebugger = makePtr<EffectDebugger>(pipelineManager);
	#endif
	}

#if defined KEYH_DEV
	void EffectContext::drawDebugParticles(IRhiCommandList* commandList, const EmitterContext& emitterContext,
		const Matrix& viewProjection, const float4& centerAndHalfSize)
	{
		_effectDebugger->drawParticles(commandList, emitterContext, viewProjection, centerAndHalfSize);
	}
#endif

	EffectContext::~EffectContext()
	{
	
	}
}
