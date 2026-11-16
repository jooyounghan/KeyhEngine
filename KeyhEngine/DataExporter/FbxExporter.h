#pragma once

namespace keyh
{
	struct FbxData;
	class MeshData;

	struct FbxConverter
	{
		static void exportMeshData(
			const FbxData& source
			, const StaticStringA& exportDirectory
		);

	};
}
