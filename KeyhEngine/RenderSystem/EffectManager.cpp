#include "RenderSystemPch.h"
#include "EffectManager.h"
#include "EffectContext.h"

namespace keyh
{
	EffectManager::EffectManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
	{
		_effectRenderContext = makePtr<EffectContext>(rhiDevice, uploadManager, pipelineManager);
	}
}
