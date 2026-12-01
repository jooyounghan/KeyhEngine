#include "RenderSystemPch.h"
#include "EffectManager.h"
#include "EffectRenderContext.h"

namespace keyh
{
	EffectManager::EffectManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
	{
		_effectRenderContext = makePtr<EffectRenderContext>(rhiDevice, uploadManager, pipelineManager);
	}
}
