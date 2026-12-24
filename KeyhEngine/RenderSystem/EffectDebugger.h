#pragma once

#if defined KEYH_DEV
namespace keyh
{
	class EffectContext;
	class EmitterContext;
	class IRhiCommandList;
	class RhiPipelineManager;

	class EffectDebugger
	{
	public:
		EffectDebugger(EffectContext* effectContext, RhiPipelineManager* pipelineManager);

	public:
		void drawParticles(
			IRhiCommandList* commandList
			, const EmitterContext& emitterContext
			, const Matrix& viewProjection
			, const float4& centerAndHalfSize
		);

	private:
		EffectContext*		_effectContext = nullptr;
		RhiPipelineManager* _pipelineManager = nullptr;
	};
}
#endif
