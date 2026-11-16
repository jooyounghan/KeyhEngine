#pragma once

namespace keyh
{
	struct FbxData;
	struct MeshData;

	struct FbxConverter
	{
		static void exportMeshData(
			const FbxData& source
			, const StaticStringA& exportDirectory
		);
	};
}