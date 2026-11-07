#include "RenderSystemPch.h"
#include "MeshCommon.h"

namespace keyh
{
	ResourceID<MeshTag> MeshTag::getMeshID(const FlyweightStringA& meshName)
	{
		return ResourceID<MeshTag>(meshName.getHash());
	}
}