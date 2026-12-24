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
		RhiVertexBufferView vertexBuffers[2];
		vertexBuffers[0] = *_effectContext->_quadVertexBuffers[0].getResourceView();
		vertexBuffers[1]._buffer = particleData;
		vertexBuffers[1]._sizeInBytes = particleData->getDesc()._width;
		vertexBuffers[1]._strideInBytes = sizeof(ParticleData);
		const RhiResourceTransition beginVertexRead = RhiResourceTransition::transitionBuffer(
			particleData, particleData->getResourceState(), EResourceStateFlag::VertexAndConstantBuffer);
		commandList->transitionResources(&beginVertexRead, 1);
		particleData->setResourceState(EResourceStateFlag::VertexAndConstantBuffer);

		commandList->setPipeline(pipelineObject);
		commandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
		commandList->setVertexBuffers(vertexBuffers, 0, 2);
		commandList->setIndexBuffer(_effectContext->_quadIndexBuffer.getResourceView());
		struct DebugDrawConstants
		{
			Matrix _viewProjection;
			float4 _centerAndHalfSize;
		};
		KEYH_STATIC_ASSERT(sizeof(DebugDrawConstants) == sizeof(float) * 20, "Debug draw constants must match the shader push constant layout.");
		const DebugDrawConstants drawConstants = { viewProjection, centerAndHalfSize };
		commandList->setPushConstants(0, &drawConstants, sizeof(drawConstants));
		commandList->drawIndexedIndirect(emitterContext.getParticleBlockDataBuffer(),
			offsetof(ParticleBlockData, _indexCountPerInstance), kMaxEmitterCount, sizeof(ParticleBlockData));

		const RhiResourceTransition endVertexRead = RhiResourceTransition::transitionBuffer(
			particleData, EResourceStateFlag::VertexAndConstantBuffer, EResourceStateFlag::Common);
		commandList->transitionResources(&endVertexRead, 1);
		particleData->setResourceState(EResourceStateFlag::Common);
	}
}
#endif
