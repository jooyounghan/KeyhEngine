#pragma once

namespace keyh
{
	struct MeshHandle
	{

	};

	RESOURCE_TAG(MeshTag)
	{
		MeshHandle _meshHandle;

		static ResourceID<MeshTag> getMeshID(const FlyweightStringA& meshName);
	};

	using MeshID = ResourceID<MeshTag>;
}
