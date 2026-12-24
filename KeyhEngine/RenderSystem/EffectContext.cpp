#include "RenderSystemPch.h"
#include "EffectContext.h"
#include "IRhiDevice.h"

#if defined KEYH_DEV
#include "EffectDebugger.h"
#endif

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
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "EffectContext requires an RHI device at construction.");
		KEYH_ASSERT(uploadManager != nullptr, "EffectContext requires an upload manager at construction.");
		KEYH_ASSERT(pipelineManager != nullptr, "EffectContext requires a pipeline manager at construction.");

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(ParticleData) * kMaxParticleCount;
		_particleDataBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		_particleDataBufferPrev = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);

		_quadVertexBuffers = createQuadVertices(rhiDevice, uploadManager);
		_quadIndexBuffer = createQuadIndices(rhiDevice, uploadManager);
	#if defined KEYH_DEV
		_effectDebugger = makePtr<EffectDebugger>(this, pipelineManager);
	#endif
	}

#if defined KEYH_DEV
	void EffectContext::drawDebugParticles(IRhiCommandList* commandList, const EmitterContext& emitterContext,
		const Matrix& viewProjection, const float4& centerAndHalfSize)
	{
		_effectDebugger->drawParticles(commandList, emitterContext, viewProjection, centerAndHalfSize);
	}
#endif

	EffectContext::~EffectContext()
	{
	
	}
}
