#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"
#include "EmitterDataIndexer.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, EmitterDataIndexer* emitterDataIndexer
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _emitterDataIndexer(emitterDataIndexer)
	{

	}

	void EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		_emitterDataIndexer->allocateEmitterData(resource);
	}

	void EmitterResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		_emitterDataIndexer->deallocateEmitterData(resource);
	}
}
