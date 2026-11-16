#pragma once
#include "ReflectiveResourceLoader.h"
#include "RhiEnum.h"
#include "RhiUploadTicket.h"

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

	struct VertexBufferResource
	{
		friend class MeshManager;

	private:
		Ptr<IRhiBuffer>		_uploadBuffer;
		Ptr<IRhiBuffer>		_defaultBuffer;
		RhiUploadTicket		_uploadTicket;
		RhiVertexBufferView _bufferView;

	public:
		inline const RhiVertexBufferView& getBufferView() const { return _bufferView; }
		inline bool isValid() const { return _defaultBuffer != nullptr && _uploadTicket.isValid(); }
	};

	struct IndexBufferResource
	{
		friend class MeshManager;

	private:
		Ptr<IRhiBuffer>		_uploadBuffer;
		Ptr<IRhiBuffer>		_defaultBuffer;
		RhiUploadTicket		_uploadTicket;
		RhiIndexBufferView	_bufferView;

	public:
		inline const RhiIndexBufferView& getBufferView() const { return _bufferView; }
		inline bool isValid() const { return _defaultBuffer != nullptr && _uploadTicket.isValid(); }

	};

	class REFLECTIVE(MeshData)
	{
		friend class MeshManager;
		friend class MeshDataBuilder;
		KEYH_REFLECT_DECLARE_BODY(MeshData)

	public:
		~MeshData();

	public:
		MeshData(const MeshData&) = delete;
		MeshData& operator=(const MeshData&) = delete;

	public:
		MeshData(MeshData&&) = default;
		MeshData& operator=(MeshData&&) = default;

	REFLECT_PRIVATE:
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

	private:
		Vector<VertexBufferResource>	_vertexBufferResources;
		IndexBufferResource				_indexBufferResource;
	};

	class MeshDataBuilder
	{
	public:
		inline void setUvChannelCount(uint8 channelCount) { _meshData._uvChannelCount = channelCount; }
		inline void setVertexColorChannelCount(uint8 channelCount) { _meshData._vertexColorChannelCount = channelCount; }

	public:
		inline void reserveVertices(size_t count) { _meshData._vertices.reserve(count); }
		inline void reserveIndices(size_t count) { _meshData._indices.reserve(count); }
		inline void reserveTextureCoordinates(size_t count) { _meshData._textureCoordinates.reserve(count); }
		inline void reserveVertexColors(size_t count) { _meshData._vertexColors.reserve(count); }
		inline void reserveBoneWeights(size_t count) { _meshData._boneWeights.reserve(count); }
		inline void reserveBoneMatrices(size_t count) { _meshData._boneMatrices.reserve(count); }

	public:
		inline void addVertex(const Vertex& vertex) { _meshData._vertices.push_back(vertex); }
		inline void addIndex(uint32 index) { _meshData._indices.push_back(index); }
		inline void addTextureCoordinate(const TextureCoordinate& coordinate) { _meshData._textureCoordinates.push_back(coordinate); }
		inline void addVertexColor(const VertexColor& color) { _meshData._vertexColors.push_back(color); }
		inline void addBoneWeight(const BoneWeight& weight) { _meshData._boneWeights.push_back(weight); }
		inline void addBoneMatrix(const Matrix& matrix) { _meshData._boneMatrices.push_back(matrix); }

	public:
		MeshData build();

	private:
		MeshData _meshData;
	};
}

#include "generated/MeshData.reflect_generated.inl"
