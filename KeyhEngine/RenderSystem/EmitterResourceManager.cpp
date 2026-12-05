#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"
#include "EffectConstants.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _emitterDataIndexGenerator(kMaxEmitterDataCount)
	{

	}

	void EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		resource->_emitterDataIndex = _emitterDataIndexGenerator.allocateIndex();
	}

	void EmitterResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		_emitterDataIndexGenerator.deallocateIndex(resource->_emitterDataIndex);
	}
}
