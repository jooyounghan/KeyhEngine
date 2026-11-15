#pragma once

namespace keyh
{
	struct FbxData;
	struct MeshBinaryData;

	struct FbxConverter
	{
		static void exportMeshBinaryData(
			const FbxData& source
			, const StaticStringA& exportDirectory
		);
	};
}