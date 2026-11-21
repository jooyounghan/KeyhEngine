#include "RenderSystemPch.h"
#include "MeshResourceManager.h"
#include "RhiUploadManager.h"
#include "IRhiBuffer.h"

namespace keyh
{
	template<typename T>
	bool MeshResourceManager::createVertexBuffer(
		const Vector<T>& data
		, uint32 strideInBytes
		, RhiVertexBuffer& result
	)
	{
		if (data.empty() || strideInBytes == 0 || data.size() > UINT32_MAX / sizeof(T))
		{
			KEYH_ASSERT(false, "A vertex stream must contain data and fit in an RHI buffer.");
			return false;
		}

		const uint32 sizeInBytes = static_cast<uint32>(data.size() * sizeof(T));

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeInBytes;

		result = RhiVertexBuffer(_rhiDevice, _uploadManager, bufferDesc, data.data(), strideInBytes);
		return result.getResource() != nullptr && result.getResourceView() != nullptr;
	}

	bool MeshResourceManager::createIndexBuffer(
		const Vector<uint32>& data
		, RhiIndexBuffer& result
	)
	{
		if (data.empty() || data.size() > UINT32_MAX / sizeof(uint32))
		{
			KEYH_ASSERT(false, "Index data must contain elements and fit in an RHI buffer.");
			return false;
		}

		const uint32 sizeInBytes = static_cast<uint32>(data.size() * sizeof(uint32));

		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeInBytes;

		result = RhiIndexBuffer(_rhiDevice, _uploadManager, bufferDesc, data.data(), EIndexFormat::UInt32);
		return result.getResource() != nullptr && result.getResourceView() != nullptr;
	}

	MeshResourceManager::MeshResourceManager(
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

	void MeshResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, MeshData* resource
	)
	{
		if (_rhiDevice == nullptr || _uploadManager == nullptr || resource == nullptr || resource->_vertices.empty())
		{
			KEYH_ASSERT(false, "Mesh loading requires an RHI device, upload manager, and mesh vertex data.");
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

		Vector<RhiVertexBuffer> vertexResources;

		// Vertex
		RhiVertexBuffer vertexResource;
		if (createVertexBuffer(resource->_vertices, sizeof(Vertex), vertexResource) == false)
			return;
		vertexResources.push_back(keyh::move(vertexResource));

		// Texture Coordinates
		if (resource->_textureCoordinates.empty() == false)
		{
			RhiVertexBuffer textureCoordinateResource;
			if (createVertexBuffer(resource->_textureCoordinates,
				sizeof(TextureCoordinate) * resource->_uvChannelCount, textureCoordinateResource) == false)
				return;
			vertexResources.push_back(keyh::move(textureCoordinateResource));
		}

		// Vertex Colors
		if (resource->_vertexColors.empty() == false)
		{
			RhiVertexBuffer vertexColorResource;
			if (createVertexBuffer(resource->_vertexColors,
				sizeof(VertexColor) * resource->_vertexColorChannelCount, vertexColorResource) == false)
				return;
			vertexResources.push_back(keyh::move(vertexColorResource));
		}

		// Bone Weights
		if (resource->_boneWeights.empty() == false)
		{
			RhiVertexBuffer boneWeightResource;
			const uint32 strideInBytes = static_cast<uint32>(sizeof(BoneWeight) * (resource->_boneWeights.size() / vertexCount));
			if (createVertexBuffer(resource->_boneWeights, strideInBytes, boneWeightResource) == false)
				return;
			vertexResources.push_back(keyh::move(boneWeightResource));
		}
		
		// Indices
		RhiIndexBuffer indexResource;
		if (resource->_indices.empty() == false)
		{
			if (createIndexBuffer(resource->_indices, indexResource) == false)
				return;
		}

		resource->_vertexBuffers = keyh::move(vertexResources);
		resource->_indexBuffer = keyh::move(indexResource);
	}

	void MeshResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, MeshData* resource
	)
	{
	}
}
