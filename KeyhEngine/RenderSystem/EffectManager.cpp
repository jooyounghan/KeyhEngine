#include "RenderSystemPch.h"
#include "EffectManager.h"

#include "EffectContext.h"
#include "EmitterContext.h"

namespace keyh
{
	EffectManager::EffectManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
	{
		_effectContext = makePtr<EffectContext>(rhiDevice, uploadManager, pipelineManager);
		_emitterContext = makePtr<EmitterContext>(rhiDevice, uploadManager, pipelineManager);
	}
}
