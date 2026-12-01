#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class SpawnPointContext
	{
	public:
		SpawnPointContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
		);
		~SpawnPointContext();
	
	private:
		RhiAsyncBindlessBuffer	_spawnPointBuffer;
		SpawnPointData			_spawnPointDataList[kMaxSpawnPointCount];

	private:
		StaticArray<Vector<Matrix>, kMaxEmitterDataCount>	_transform;
		StaticArray<Matrix, kMaxSpawnPointCount>		_spawnPointTransformList;
		StaticArray<Matrix, kMaxSpawnPointCount>		_spawnPointTransformListPrev;
	};
}

