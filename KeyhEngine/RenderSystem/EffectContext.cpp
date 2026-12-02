#include "RenderSystemPch.h"
#include "EffectContext.h"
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

	EffectContext::EffectContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, RhiPipelineManager* pipelineManager
	)
		: _rhiDevice(rhiDevice)
		, _pipelineManager(pipelineManager)
	{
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
		static const FlyweightStringA pipelineName("EffectUpdateParticleBlock");
		static const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);

		const IRhiPipelineObject* pipelineObject = _pipelineManager->getPipelineObject(shaderId);
		if (pipelineObject == nullptr)
			return;
		
		commandList->begin();
		commandList->setPipeline(pipelineObject);
	}
}
