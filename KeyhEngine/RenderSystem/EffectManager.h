#pragma once

namespace keyh
{
	class EffectContext;
	class EmitterContext;

	class EffectManager
	{
	public:
		EffectManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, RhiPipelineManager* pipelineManager
		);

	private:
		Ptr<EffectContext>	_effectContext;
		Ptr<EmitterContext> _emitterContext;

	public:
		EffectContext* getEffectContext() const { return _effectContext.get(); }
		EmitterContext* getEmitterContext() const { return _emitterContext.get(); }
	};
}

