#include "RenderSystemPch.h"
#include "MeshBinaryData.h"

namespace keyh
{
	Ptr<MeshBinaryData> MeshBinaryData::loadResource(
		const StaticStringA& directory
		, const utf8* fileName
		, const utf8* fileExtension
	)
	{
		return makePtr<MeshBinaryData>();
	}
}
