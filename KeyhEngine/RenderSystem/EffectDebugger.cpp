#include "RenderSystemPch.h"
#include "EffectDebugger.h"

#if defined KEYH_DEV
#include "EffectContext.h"
#include "EmitterContext.h"

namespace keyh
{
	EffectDebugger::EffectDebugger(EffectContext* effectContext, RhiPipelineManager* pipelineManager)
		: _effectContext(effectContext)
		, _pipelineManager(pipelineManager)
	{
		KEYH_ASSERT(_effectContext != nullptr, "EffectDebugger requires its owning EffectContext at construction.");
		KEYH_ASSERT(_pipelineManager != nullptr, "EffectDebugger requires a pipeline manager at construction.");
	}

	void EffectDebugger::drawParticles(
		IRhiCommandList* commandList
		, const EmitterContext& emitterContext
		, const Matrix& viewProjection
		, const float4& centerAndHalfSize
	)
	{
		static const FlyweightStringA pipelineName("EffectDebugQuad");
		static const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);
		const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
		if (pipelineObject == nullptr)
		{
			KEYH_ASSERT(false, "Debug quad rendering requires the EffectDebugQuad graphics pipeline.");
			return;
		}

		IRhiBuffer* particleData = emitterContext.getParticleDataBuffer();
		const RhiVertexBufferView& vertexBuffer = *_effectContext->_quadVertexBuffers[0].getResourceView();
		const RhiResourceTransition beginVertexRead = RhiResourceTransition::transitionBuffer(
			particleData, particleData->getResourceState(), EResourceStateFlag::NonPixelShaderResource);
		commandList->transitionResources(&beginVertexRead, 1);
		particleData->setResourceState(EResourceStateFlag::NonPixelShaderResource);

		commandList->setPipeline(pipelineObject);
		commandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
		commandList->setVertexBuffers(&vertexBuffer, 0, 1);
		commandList->setPipelineResourceBuffer(1, particleData, EResourceStateFlag::NonPixelShaderResource);
		commandList->setIndexBuffer(_effectContext->_quadIndexBuffer.getResourceView());
		struct DebugDrawConstants
		{
			Matrix _viewProjection;
			float4 _centerAndHalfSize;
		};
		KEYH_STATIC_ASSERT(sizeof(DebugDrawConstants) == sizeof(float) * 20, "Debug draw constants must match the shader push constant layout.");
		const DebugDrawConstants drawConstants = { viewProjection, centerAndHalfSize };
		commandList->setPushConstants(0, &drawConstants, sizeof(drawConstants));
		commandList->drawIndexedIndirect(emitterContext.getEffectCounterBuffer());

		const RhiResourceTransition endVertexRead = RhiResourceTransition::transitionBuffer(
			particleData, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common);
		commandList->transitionResources(&endVertexRead, 1);
		particleData->setResourceState(EResourceStateFlag::Common);
	}
}
#endif
