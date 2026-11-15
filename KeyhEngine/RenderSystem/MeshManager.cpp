#include "RenderSystemPch.h"
#include "MeshManager.h"

namespace keyh
{
	MeshManager::MeshManager(const utf8* relativePath, const utf8* fileExtension)
		: ReflectiveResourceLoader<MeshBinaryData>(relativePath, fileExtension)
	{
	}

	void MeshManager::onResourceLoad(const FlyweightStringA& resourceName, MeshBinaryData* resource)
	{

	}

	void MeshManager::onResourceUnload(const FlyweightStringA& resourceName, MeshBinaryData* resource)
	{
	
	}
}
