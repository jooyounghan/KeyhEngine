#include "RenderSystemPch.h"
#include "MeshData.h"
#include "IRhiBuffer.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(Vertex);
	KEYH_REFLECT_DEFINE_BODY(TextureCoordinate);
	KEYH_REFLECT_DEFINE_BODY(VertexColor);
	KEYH_REFLECT_DEFINE_BODY(BoneWeight);
	KEYH_REFLECT_DEFINE_BODY(MeshData);

	MeshData::~MeshData()
	{
	}

	MeshData MeshDataBuilder::build()
	{
		return keyh::move(_meshData);
	}
}
#include "generated/MeshData.reflect_generated.cpp.inl"
