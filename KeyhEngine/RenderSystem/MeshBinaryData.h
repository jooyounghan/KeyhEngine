#pragma once
#include "RawResourceLoader.h"

namespace keyh
{
	struct MeshBinaryData
	{
		struct Vertex
		{
			half4 _test;
		};

		static Ptr<MeshBinaryData> loadResource(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);
	};

	using MeshResourceManager = RawResourceLoader<MeshBinaryData>;
}

