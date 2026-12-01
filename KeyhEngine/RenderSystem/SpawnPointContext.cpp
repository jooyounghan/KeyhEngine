#include "RenderSystemPch.h"
#include "SpawnPointContext.h"
#include "Emitter.h"

namespace keyh
{
	SpawnPointContext::SpawnPointContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
	{
		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(_spawnPointDataList);
		_spawnPointBuffer = RhiAsyncBindlessBuffer(rhiDevice, uploadManager, bufferDesc);
		}

	SpawnPointContext::~SpawnPointContext()
	{}

	//Matrix* SpawnPointContext::getSpawnPointTransform(uint32 emitterIndex)
	//{
	//	const SpawnPointEntry& spawnPointEntry = _spawnPointEntryList[emitterIndex];
	//	if (spawnPointEntry._spawnPointCount == kInvalidUint16 
	//		|| spawnPointEntry._spawnPointOffset == kInvalidUint16)
	//		return nullptr;

	//	return &_spawnPointTransformList[spawnPointEntry._spawnPointOffset];
	//}

	//void SpawnPointContext::updateSpawnPointBuffer(EmitterList& emitterList)
	//{
	//	uint32 spawnPointOffset = 0;
	//	for (uint32 emitterIndex = 0; emitterIndex < kMaxEmitterDataCount; ++emitterIndex)
	//	{
	//		Emitter* emitter = &emitterList[emitterIndex];
	//		if (emitter->isValid() == false)
	//			continue;

	//		emitter->_spawnPointOffset = spawnPointOffset;
	//		uint32 spawnPointCount = emitter->_spawnPointCount;

	//		if (spawnPointOffset + spawnPointCount > kMaxSpawnPointCount)
	//		{
	//			KEYH_ASSERT_DEV(false, "Maximum spawn point count exceeded.");
	//			spawnPointCount = kMaxSpawnPointCount - spawnPointOffset;
	//		}

	//		for (uint32 localIndex = 0; localIndex < spawnPointCount; ++localIndex)
	//		{
	//			const uint32 spawnPointIndex = spawnPointOffset + localIndex;
	//			SpawnPointData& spawnPointData = _spawnPointDataList[spawnPointIndex];
	//		}
	//		spawnPointIndex += spawnPointCount;
	//	}
	//}
}
