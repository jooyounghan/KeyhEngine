#pragma once
#include "RawResourceLoader.h"

namespace keyh
{
	struct FbxData
	{
		static constexpr uint32 kTextureCoordinateChannelCount = 8;
		static constexpr uint32 kColorChannelCount = 8;

		struct Vertex
		{
			float3 _position;
			float3 _normal;
			float3 _tangent;
			float3 _bitangent;
		};

		struct TextureCoordinate
		{
			float2 _uv[kTextureCoordinateChannelCount];
		};

		struct VertexColor
		{
			float4 _color[kColorChannelCount];
		};

		struct VertexWeight
		{
			uint32	_vertexIndex = 0;
			float	_weight = 0.f;
		};

		static constexpr uint32 kMaxBoneInfluences = 4;
		struct Bone
		{
			StaticStringA	_name;
			Matrix			_offsetMatrix = Matrix::Identity;
			Vector<VertexWeight>	_weights;
		};

		struct Mesh
		{
			StaticStringA				_name;
			uint32						_materialIndex = 0;
			bool						_hasNormals = false;
			bool						_hasTangents = false;
			uint32						_textureCoordinateComponents[kTextureCoordinateChannelCount] = {};
			bool						_hasColors[kColorChannelCount] = {};
			Vector<Vertex>				_vertices;
			Vector<TextureCoordinate>	_textureCoordinates;
			Vector<VertexColor>			_vertexColors;
			Vector<uint32>				_indices;
			Vector<Bone>				_bones;
		};

		struct Texture
		{
			uint32			_type = 0;
			StaticStringA	_path;
		};

		struct Material
		{
			StaticStringA	_name;
			float3			_diffuseColor = float3::One;
			float3			_specularColor;
			float3			_emissiveColor;
			float			_opacity = 1.f;
			float			_shininess = 0.f;
			Vector<Texture>	_textures;
		};

		struct Node
		{
			StaticStringA	_name;
			int32			_parentIndex = -1;
			Matrix			_localTransform = Matrix::Identity;
			Vector<uint32>	_meshIndices;
			Vector<uint32>	_childIndices;
		};

		struct VectorKey
		{
			double	_time = 0.0;
			float3	_value;
		};

		struct RotationKey
		{
			double		_time = 0.0;
			Quaternion	_value;
		};

		struct AnimationChannel
		{
			StaticStringA			_nodeName;
			Vector<VectorKey>		_positionKeys;
			Vector<RotationKey>		_rotationKeys;
			Vector<VectorKey>		_scalingKeys;
		};

		struct Animation
		{
			StaticStringA				_name;
			double						_duration = 0.0;
			double						_ticksPerSecond = 0.0;
			Vector<AnimationChannel>	_channels;
		};

		Vector<Mesh>		_meshes;
		Vector<Material>	_materials;
		Vector<Node>		_nodes;
		Vector<Animation>	_animations;

		static Ptr<FbxData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);
	};

	using FbxResourceManager = RawResourceLoader<FbxData>;
}

