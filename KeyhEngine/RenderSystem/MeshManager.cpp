#include "RenderSystemPch.h"
#include "MeshManager.h"

namespace keyh
{
	namespace
	{
		struct GpuVertexData
		{
			half4 _position;
			half4 _normal;
			half4 _tangent;
		};

		struct GpuTextureCoordinateData
		{
			half2 _uv;
		};

		struct GpuVertexColorData
		{
			half4 _color;
		};

		struct GpuBoneWeightData
		{
			uint16 _boneIndex;
			half _weight;
		};

		static_assert(sizeof(GpuVertexData) == 24, "Packed vertex input data must match the half4 input layout.");
		static_assert(sizeof(GpuTextureCoordinateData) == 4, "Packed texture coordinate data must match the half2 input layout.");
		static_assert(sizeof(GpuVertexColorData) == 8, "Packed vertex color data must contain one half4.");
		static_assert(sizeof(GpuBoneWeightData) == 4, "Packed bone weight data must contain one uint16 and one half.");
	}

	template<typename T>
	bool MeshManager::createVertexBufferResource(
		const Vector<T>& data
		, uint32 strideInBytes
		, VertexBufferResource& result
	)
	{
		if (data.empty() || strideInBytes == 0 || data.size() > UINT32_MAX / sizeof(T))
		{
			KEYH_ASSERT(false, "A vertex stream must contain data and fit in an RHI buffer.");
			return false;
		}

		const uint32 sizeInBytes = static_cast<uint32>(data.size() * sizeof(T));
		if (result._bufferTransferContext.initialize(_rhiDevice, _uploadManager, data.data(), sizeInBytes) == false)
			return false;

		result._bufferView._buffer = result._bufferTransferContext.getBuffer();
		result._bufferView._sizeInBytes = sizeInBytes;
		result._bufferView._strideInBytes = strideInBytes;
		return true;
	}

	bool MeshManager::createIndexBufferResource(
		const Vector<uint32>& data
		, IndexBufferResource& result
	)
	{
		if (data.empty() || data.size() > UINT32_MAX / sizeof(uint32))
		{
			KEYH_ASSERT(false, "Index data must contain elements and fit in an RHI buffer.");
			return false;
		}

		const uint32 sizeInBytes = static_cast<uint32>(data.size() * sizeof(uint32));
		if (result._bufferTransferContext.initialize(_rhiDevice, _uploadManager, data.data(), sizeInBytes) == false)
			return false;

		result._bufferView._buffer = result._bufferTransferContext.getBuffer();
		result._bufferView._sizeInBytes = sizeInBytes;
		result._bufferView._format = EIndexFormat::UInt32;
		return true;
	}

	MeshManager::MeshManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<MeshData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
	{
	}

	void MeshManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, MeshData* resource
	)
	{
		if (_rhiDevice == nullptr || resource == nullptr || resource->_vertices.empty())
		{
			KEYH_ASSERT(false, "Mesh loading requires an RHI device and mesh vertex data.");
			return;
		}

		const size_t vertexCount = resource->_vertices.size();
		if ((resource->_uvChannelCount != 0 && resource->_textureCoordinates.size() != vertexCount * resource->_uvChannelCount)
			|| (resource->_vertexColorChannelCount != 0 && resource->_vertexColors.size() != vertexCount * resource->_vertexColorChannelCount)
			|| (resource->_boneWeights.empty() == false && resource->_boneWeights.size() % vertexCount != 0))
		{
			KEYH_ASSERT(false, "Mesh vertex streams must match the vertex count and channel counts.");
			return;
		}

		Vector<VertexBufferResource> vertexResources;

		// Vertex
		Vector<GpuVertexData> gpuVertices;
		gpuVertices.resize(vertexCount);
		for (size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
		{
			gpuVertices[vertexIndex]._position = resource->_vertices[vertexIndex]._position;
			gpuVertices[vertexIndex]._normal = resource->_vertices[vertexIndex]._normal;
			gpuVertices[vertexIndex]._tangent = resource->_vertices[vertexIndex]._tangent;
		}

		VertexBufferResource vertexResource;
		if (createVertexBufferResource(gpuVertices, sizeof(GpuVertexData), vertexResource) == false)
			return;
		vertexResources.push_back(keyh::move(vertexResource));

		// Texture Coordinates
		if (resource->_textureCoordinates.empty() == false)
		{
			Vector<GpuTextureCoordinateData> gpuTextureCoordinates;
			gpuTextureCoordinates.resize(resource->_textureCoordinates.size());
			for (size_t coordinateIndex = 0; coordinateIndex < resource->_textureCoordinates.size(); ++coordinateIndex)
				gpuTextureCoordinates[coordinateIndex]._uv = resource->_textureCoordinates[coordinateIndex]._uv;

			VertexBufferResource textureCoordinateResource;
			if (createVertexBufferResource(gpuTextureCoordinates,
				sizeof(GpuTextureCoordinateData) * resource->_uvChannelCount, textureCoordinateResource) == false)
				return;
			vertexResources.push_back(keyh::move(textureCoordinateResource));
		}

		// Vertex Colors
		if (resource->_vertexColors.empty() == false)
		{
			Vector<GpuVertexColorData> gpuVertexColors;
			gpuVertexColors.resize(resource->_vertexColors.size());
			for (size_t colorIndex = 0; colorIndex < resource->_vertexColors.size(); ++colorIndex)
				gpuVertexColors[colorIndex]._color = resource->_vertexColors[colorIndex]._color;

			VertexBufferResource vertexColorResource;
			if (createVertexBufferResource(gpuVertexColors,
				sizeof(GpuVertexColorData) * resource->_vertexColorChannelCount, vertexColorResource) == false)
				return;
			vertexResources.push_back(keyh::move(vertexColorResource));
		}

		// Bone Weights
		if (resource->_boneWeights.empty() == false)
		{
			Vector<GpuBoneWeightData> gpuBoneWeights;
			gpuBoneWeights.resize(resource->_boneWeights.size());
			for (size_t weightIndex = 0; weightIndex < resource->_boneWeights.size(); ++weightIndex)
			{
				gpuBoneWeights[weightIndex]._boneIndex = resource->_boneWeights[weightIndex]._boneIndex;
				gpuBoneWeights[weightIndex]._weight = resource->_boneWeights[weightIndex]._weight;
			}

			VertexBufferResource boneWeightResource;
			const uint32 strideInBytes = static_cast<uint32>(sizeof(GpuBoneWeightData) * (resource->_boneWeights.size() / vertexCount));
			if (createVertexBufferResource(gpuBoneWeights, strideInBytes, boneWeightResource) == false)
				return;
			vertexResources.push_back(keyh::move(boneWeightResource));
		}
		
		// Indices
		IndexBufferResource indexResource;
		if (resource->_indices.empty() == false)
		{
			if (createIndexBufferResource(resource->_indices, indexResource) == false)
				return;
		}

		resource->_vertexBufferResources = keyh::move(vertexResources);
		resource->_indexBufferResource = keyh::move(indexResource);
	}

	void MeshManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, MeshData* resource
	)
	{
	}
}
