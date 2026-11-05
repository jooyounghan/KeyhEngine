#include "RhiSystemPch.h"
#include "MeshTag.h"

namespace keyh
{
	ResourceID<MeshTag> MeshTag::getMeshID(const FlyweightStringA& meshName)
	{
		return ResourceID<MeshTag>(meshName.getHash());
	}
}