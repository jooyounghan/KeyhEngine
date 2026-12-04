#pragma once

namespace keyh
{
	class EffectContext;

	class EffectManager
	{
	public:
		EffectManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);

	private:
		Ptr<EffectContext> _effectRenderContext;
		
	public:
		EffectContext* getEffectRenderContext() const { return _effectRenderContext.get(); }
	};
}

