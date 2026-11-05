#pragma once

namespace keyh
{
	struct MeshHandle
	{

	};

	struct MeshTag
	{
		MeshHandle _meshHandle;

		static ResourceID<MeshTag> getMeshID(const FlyweightStringA& meshName);
	};
}
