#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
	{
	
	}

	void EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
	}

	void EmitterResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
	}
}
