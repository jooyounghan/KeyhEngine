#include "RenderSystemPch.h"
#include "EffectContext.h"
#include "EmitterContext.h"
#include "IRhiBuffer.h"
#include "IRhiCommandList.h"
#include "IRhiDevice.h"
#include "IRhiPipelineObject.h"
#include "RhiPipelineManager.h"

namespace keyh
{
	static Vector<RhiVertexBuffer> createQuadVertices(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
	{
		static const half4 quadPositions[] =
		{
			{ half4(-1.0f, -1.0f, 0.0f, 1.0f) },
			{ half4(-1.0f,  1.0f, 0.0f, 1.0f) },
			{ half4(1.0f,   1.0f, 0.0f, 1.0f) },
			{ half4(1.0f,  -1.0f, 0.0f, 1.0f) }
		};

		static const half4 quadTexCoords[] =
		{
			{ half4(0.0f, 1.0f, 0.0f, 0.0f) },
			{ half4(0.0f, 0.0f, 0.0f, 0.0f) },
			{ half4(1.0f, 0.0f, 0.0f, 0.0f) },
			{ half4(1.0f, 1.0f, 0.0f, 0.0f) }
		};

		Vector<RhiVertexBuffer> quadVertexBuffers;

		RhiBufferDesc positionBufferDesc;
		positionBufferDesc._dimension = EResourceDimension::Buffer;
		positionBufferDesc._width = sizeof(quadPositions);

		quadVertexBuffers.emplace_back(
			rhiDevice
			, uploadManager
			, positionBufferDesc
			, quadPositions
			, static_cast<uint32>(sizeof(half4))
		);

		RhiBufferDesc texCoordBufferDesc;
		texCoordBufferDesc._dimension = EResourceDimension::Buffer;
		texCoordBufferDesc._width = sizeof(quadTexCoords);

		quadVertexBuffers.emplace_back(
			rhiDevice
			, uploadManager
			, texCoordBufferDesc
			, quadTexCoords
			, static_cast<uint32>(sizeof(half4))
		);

		return quadVertexBuffers;
	};

	static RhiIndexBuffer createQuadIndices(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
	{
		static const uint16 quadIndices[] = { 0, 1, 2, 0, 2, 3 };

		RhiBufferDesc indexBufferDesc;
		indexBufferDesc._dimension = EResourceDimension::Buffer;
		indexBufferDesc._width = sizeof(quadIndices);

		return RhiIndexBuffer(rhiDevice, uploadManager, indexBufferDesc, quadIndices, EIndexFormat::UInt16);
	};

	EffectContext::EffectContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
		: _rhiDevice(rhiDevice)
		, _pipelineManager(pipelineManager)
	{
		if (_rhiDevice == nullptr || _pipelineManager == nullptr)
		{
			KEYH_ASSERT(false, "Effect context creation requires a device and pipeline manager.");
			return;
		}
		_emitterContext = makePtr<EmitterContext>(rhiDevice, uploadManager);

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(ParticleData) * kMaxParticleCount;
		_particleDataBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		_particleDataBufferPrev = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

		_quadVertexBuffers = createQuadVertices(rhiDevice, uploadManager);
		_quadIndexBuffer = createQuadIndices(rhiDevice, uploadManager);
	}

	EffectContext::~EffectContext()
	{
	
	}

	void EffectContext::updateParticleBlockGPU(IRhiCommandList* commandList)
	{
		if (commandList == nullptr || _emitterContext == nullptr || _pipelineManager == nullptr)
		{
			KEYH_ASSERT(false, "Particle block updates require a command list, managers.");
			return;
		}
		if (commandList->getQueueType() != ECommandQueueType::Direct
			&& commandList->getQueueType() != ECommandQueueType::Compute)
		{
			KEYH_ASSERT(false, "Particle block updates require a Direct or Compute command list.");
			return;
		}

		_emitterContext->updateEmitterBuffer();

		IRhiBuffer* emitterBlockBuffer = _emitterContext->getEmitterBlockBuffer();
		if (emitterBlockBuffer == nullptr || emitterBlockBuffer->isValid() == false)
		{
			KEYH_ASSERT(false, "Particle block updates require an uploaded emitter block buffer.");
			return;
		}

		IRhiBuffer* particleBlockBuffer = _emitterContext->getParticleBlockBuffer();
		IRhiBuffer* particleBlockBufferPrev = _emitterContext->getParticleBlockBufferPrev();
		if (particleBlockBuffer == nullptr || particleBlockBufferPrev == nullptr
			|| particleBlockBuffer->isValid() == false || particleBlockBufferPrev->isValid() == false)
		{
			KEYH_ASSERT(false, "Particle block updates require valid particle block buffers.");
			return;
		}

		static const FlyweightStringA pipelineName("EffectUpdateParticleBlock");
		static const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);

		const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
		if (pipelineObject == nullptr || pipelineObject->getType() != ERhiPipelineType::Compute)
		{
			KEYH_ASSERT(false, "Particle block updates require the EffectUpdateParticleBlock compute pipeline.");
			return;
		}

		commandList->begin();
		const RhiResourceBarrier beginBarriers[] =
		{
			RhiResourceBarrier::transitionBuffer(particleBlockBuffer, EResourceStateFlag::Common, EResourceStateFlag::UnorderedAccess),
			RhiResourceBarrier::transitionBuffer(particleBlockBufferPrev, EResourceStateFlag::Common, EResourceStateFlag::NonPixelShaderResource),
			RhiResourceBarrier::transitionBuffer(emitterBlockBuffer, EResourceStateFlag::Common, EResourceStateFlag::NonPixelShaderResource)
		};
		commandList->resourceBarrier(beginBarriers, 3);
		commandList->setPipeline(pipelineObject);
		commandList->setPipelineResourceBuffer(0, particleBlockBuffer);
		commandList->setPipelineResourceBuffer(1, particleBlockBufferPrev);
		commandList->setPipelineResourceBuffer(2, emitterBlockBuffer);
		const uint32 groupCount = static_cast<uint32>((kMaxEmitterCount + kParticleBlockUpdateThreadCount - 1) / kParticleBlockUpdateThreadCount);
		commandList->dispatch(groupCount, 1, 1);
		const RhiResourceBarrier endBarriers[] =
		{
			RhiResourceBarrier::transitionBuffer(particleBlockBuffer, EResourceStateFlag::UnorderedAccess, EResourceStateFlag::Common),
			RhiResourceBarrier::transitionBuffer(particleBlockBufferPrev, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common),
			RhiResourceBarrier::transitionBuffer(emitterBlockBuffer, EResourceStateFlag::NonPixelShaderResource, EResourceStateFlag::Common)
		};
		commandList->resourceBarrier(endBarriers, 3);
		commandList->end();
	}
	
	void EffectContext::swapBuffers()
	{
		if (_emitterContext != nullptr)
			_emitterContext->swapBuffers();
	}
}
