#include "RenderSystemPch.h"
#include "EffectManager.h"
#include "EffectRenderContext.h"

namespace keyh
{
	EffectManager::EffectManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
	{
		_effectRenderContext = makePtr<EffectRenderContext>(rhiDevice, uploadManager);
	}
}
