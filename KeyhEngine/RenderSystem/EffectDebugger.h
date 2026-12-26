#pragma once

#if defined KEYH_DEV
namespace keyh
{
	class EmitterContext;

	class EffectDebugger
	{
	public:
		explicit EffectDebugger(RhiPipelineManager* pipelineManager);

	public:
		void drawParticles(
			IRhiCommandList* commandList
			, const EmitterContext& emitterContext
			, const Matrix& viewProjection
			, const float4& centerAndHalfSize
		);

	private:
		RhiPipelineManager* _pipelineManager = nullptr;
	};
}
#endif
