#pragma once

namespace keyh
{
	struct MeshRawData
	{
		static Ptr<MeshRawData> loadResource(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);
	};
}

