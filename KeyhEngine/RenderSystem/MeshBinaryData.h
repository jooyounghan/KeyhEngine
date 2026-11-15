#pragma once
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	struct REFLECTIVE(Vertex)
	{
		KEYH_REFLECT_DECLARE_BODY(Vertex)

		KEYH_REFLECT_PROPERTY()
		half4 _position;
		KEYH_REFLECT_PROPERTY()
		half4 _normal;
		KEYH_REFLECT_PROPERTY()
		half4 _tangent;
	};

	struct REFLECTIVE(TextureCoordinate)
	{
		KEYH_REFLECT_DECLARE_BODY(TextureCoordinate)
		KEYH_REFLECT_PROPERTY()
		half2 _uv;
	};

	struct REFLECTIVE(VertexColor)
	{
		KEYH_REFLECT_DECLARE_BODY(VertexColor)

		KEYH_REFLECT_PROPERTY()
		half4 _color;
	};

	struct REFLECTIVE(BoneWeight)
	{
		KEYH_REFLECT_DECLARE_BODY(BoneWeight)

		KEYH_REFLECT_PROPERTY()
		uint16	_boneIndex = 0;
		KEYH_REFLECT_PROPERTY()
		half	_weight = half::Zero;
	};

	struct REFLECTIVE(MeshBinaryData)
	{
		KEYH_REFLECT_DECLARE_BODY(MeshBinaryData)

		KEYH_REFLECT_PROPERTY()
		Vector<Vertex>				_vertices;

		KEYH_REFLECT_PROPERTY()
		Vector<uint32>				_indices;

		KEYH_REFLECT_PROPERTY()
		uint8						_uvChannelCount = 0;
		KEYH_REFLECT_PROPERTY()
		uint8						_vertexColorChannelCount = 0;

		KEYH_REFLECT_PROPERTY()
		Vector<TextureCoordinate>	_textureCoordinates;
		KEYH_REFLECT_PROPERTY()
		Vector<VertexColor>			_vertexColors;

		KEYH_REFLECT_PROPERTY()
		Vector<BoneWeight>			_boneWeights;
		KEYH_REFLECT_PROPERTY()
		Vector<Matrix>				_boneMatrices;
	};
}

#include "generated/MeshBinaryData.reflect_generated.inl"
