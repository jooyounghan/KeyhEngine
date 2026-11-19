#pragma once
#include "RhiUploadTicket.h"

namespace keyh
{
	struct Vertex
	{
		half4 _position;
		half4 _normal;
		half4 _tangent;
	};
	KEYH_STATIC_ASSERT(sizeof(Vertex) == 24, "Vertex must match the GPU input layout.");

	struct TextureCoordinate
	{
		half2 _uv;
	};
	KEYH_STATIC_ASSERT(sizeof(TextureCoordinate) == 4, "TextureCoordinate must match the GPU input layout.");

	struct VertexColor
	{
		half4 _color;
	};
	KEYH_STATIC_ASSERT(sizeof(VertexColor) == 8, "VertexColor must match the GPU input layout.");

	struct BoneWeight
	{
		uint16 _boneIndex = 0;
		half _weight = half::Zero;
	};
	KEYH_STATIC_ASSERT(sizeof(BoneWeight) == 4, "BoneWeight must match the GPU input layout.");

	template<typename T>
	struct MeshBufferResource
	{
		friend class MeshResourceManager;

	private:
		Ptr<IRhiBuffer>				_buffer;
		RhiUploadTicket				_uploadTicket;

	private:
		T							_bufferView;

	public:
		inline const T& getBufferView() const { return _bufferView; }
		inline bool isValid() const { return _uploadTicket.isValid() && _uploadTicket.isComplete(); }
	};

	using VertexBufferResource = MeshBufferResource<RhiVertexBufferView>;
	using IndexBufferResource = MeshBufferResource<RhiIndexBufferView>;

	class REFLECTIVE(MeshData)
	{
		friend class MeshResourceManager;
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

	public:
		inline const Vector<VertexBufferResource>& getVertexBufferResources() const { return _vertexBufferResources; }
		inline const IndexBufferResource& getIndexBufferResource() const { return _indexBufferResource; }
		inline uint8 getUvChannelCount() const { return _uvChannelCount; }
		inline uint32 getIndexCount() const { return static_cast<uint32>(_indices.size()); }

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

#pragma region ReflectPropertySerializer Specializations
namespace keyh
{
	template<>
	struct ReflectPropertySerializer<Vertex>
	{
		friend struct ReflectPropertyPolicy<Vertex>;

	protected:
		static bool isEqual(const Vertex& a, const Vertex& b);
		static void serializeToJson(IBuffer* buffer, const Vertex& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, Vertex& value);
		static void serializeToBinary(IBuffer* buffer, const Vertex& value);
		static size_t deserializeFromBinary(const void* data, size_t size, Vertex& value);
	};

	template<>
	struct ReflectPropertySerializer<TextureCoordinate>
	{
		friend struct ReflectPropertyPolicy<TextureCoordinate>;

	protected:
		static bool isEqual(const TextureCoordinate& a, const TextureCoordinate& b);
		static void serializeToJson(IBuffer* buffer, const TextureCoordinate& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, TextureCoordinate& value);
		static void serializeToBinary(IBuffer* buffer, const TextureCoordinate& value);
		static size_t deserializeFromBinary(const void* data, size_t size, TextureCoordinate& value);
	};

	template<>
	struct ReflectPropertySerializer<VertexColor>
	{
		friend struct ReflectPropertyPolicy<VertexColor>;

	protected:
		static bool isEqual(const VertexColor& a, const VertexColor& b);
		static void serializeToJson(IBuffer* buffer, const VertexColor& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, VertexColor& value);
		static void serializeToBinary(IBuffer* buffer, const VertexColor& value);
		static size_t deserializeFromBinary(const void* data, size_t size, VertexColor& value);
	};


	template<>
	struct ReflectPropertySerializer<BoneWeight>
	{
		friend struct ReflectPropertyPolicy<BoneWeight>;

	protected:
		static bool isEqual(const BoneWeight& a, const BoneWeight& b);
		static void serializeToJson(IBuffer* buffer, const BoneWeight& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, BoneWeight& value);
		static void serializeToBinary(IBuffer* buffer, const BoneWeight& value);
		static size_t deserializeFromBinary(const void* data, size_t size, BoneWeight& value);
	};
}
#pragma endregion

#include "generated/MeshData.reflect_generated.inl"
