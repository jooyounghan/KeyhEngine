#include "RenderSystemPch.h"
#include "EffectRenderContext.h"

#include "Emitter.h"
#include "EmitterData.h"
#include "EmitterContext.h"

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

	EffectRenderContext::EffectRenderContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
		: _rhiDevice(rhiDevice)
	{
		_emitterContext = makePtr<EmitterContext>();

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(_emitterBufferData);

		_emitterBuffer = RhiAsyncBindlessBuffer(rhiDevice, uploadManager, bufferDesc);

		bufferDesc._width = sizeof(_particleBufferData);
		_particleBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

		_quadVertexBuffers = createQuadVertices(rhiDevice, uploadManager);
		_quadIndexBuffer = createQuadIndices(rhiDevice, uploadManager);

		bufferDesc._width = sizeof(RhiIndirectDrawArguments);
		bufferDesc._resourceFlags = EResourceFlag::UnorderedAccess;
		_indirectRenderCommandBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		_indirectSimulationCommandBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
	}

	EffectRenderContext::~EffectRenderContext()
	{
	
	}

	void EffectRenderContext::updateEmitterBufferData(const Emitter* emitter, const uint32 emitterIndex)
	{
		if (emitterIndex >= kMaxEmitterCount)
		{
			KEYH_ASSERT_DEV(false, "Emitter index out of range.");
			return;
		}

		GpuEmitterData& gpuEmitterData = _emitterBufferData[emitterIndex];
		gpuEmitterData._simulationMaterialBindlessIndex = 0;
		gpuEmitterData._renderMaterialBindlessIndex = 0;

		const EmitterData* emitterData = emitter->getEmitterData();
		const EmitterSpawnData& emitterSpawnData = emitterData->_emitterSpawnData;
		memcpy(&gpuEmitterData._particleLifeTimeRange, &emitterSpawnData._particleLifeTimeRange, sizeof(gpuEmitterData._particleLifeTimeRange));
		memcpy(&gpuEmitterData._spawnTimeRange, &emitterSpawnData._spawnTimeRange, sizeof(gpuEmitterData._spawnTimeRange));
		gpuEmitterData._isInfiniteParticle = emitterSpawnData.isInfiniteParticle() ? 1 : 0;
		gpuEmitterData._isInfiniteLoop = emitterSpawnData.isInfiniteLoop() ? 1 : 0;
		gpuEmitterData._loopTime = emitterSpawnData._loopTime;
		gpuEmitterData._spawnVolumeType = static_cast<uint32>(emitterSpawnData._spawnVolumeType);
		gpuEmitterData._spawnVolumeParams = emitterSpawnData._spawnVolumeParams;
		gpuEmitterData._spawnType = static_cast<uint32>(emitterSpawnData._spawnType);

		_emitterBuffer.update(&_emitterBufferData[0], sizeof(_emitterBufferData));
	}
}
