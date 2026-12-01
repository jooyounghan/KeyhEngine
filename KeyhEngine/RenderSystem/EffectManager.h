#pragma once

namespace keyh
{
	class EffectRenderContext;

	class EffectManager
	{
	public:
		EffectManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);

	private:
		Ptr<EffectRenderContext> _effectRenderContext;
		
	public:

	};
}

