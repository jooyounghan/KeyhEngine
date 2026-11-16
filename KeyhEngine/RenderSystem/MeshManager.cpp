#include "RenderSystemPch.h"
#include "MeshManager.h"
#include "IRhiBuffer.h"
#include "IRhiDevice.h"
#include "RhiUploadManager.h"

namespace keyh
{
	namespace
	{
		template<typename T>
		static bool createVertexBufferResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const Vector<T>& data
			, uint32 strideInBytes
			, VertexBufferResource& result
		)
		{
			if (data.empty() || strideInBytes == 0)
			{
				KEYH_ASSERT(false, "A vertex stream must contain data and fit in an RHI buffer.");
				return false;
			}

			RhiBufferDesc desc;
			desc._width = static_cast<uint32>(data.size() * sizeof(T));
			desc._dimension = EResourceDimension::Buffer;
			result._uploadBuffer = rhiDevice->createBuffer(desc, EHeapType::Upload);
			if (result._uploadBuffer == nullptr)
				return false;

			void* mappedData = result._uploadBuffer->map();
			if (mappedData == nullptr)
				return false;
			memcpy(mappedData, data.data(), desc._width);
			result._uploadBuffer->unmap();

			result._defaultBuffer = rhiDevice->createBuffer(desc, EHeapType::Default);
			if (result._defaultBuffer == nullptr)
				return false;

			result._uploadTicket = uploadManager->requestBufferUpload(result._uploadBuffer.get(), result._defaultBuffer.get(), desc._width);
			if (result._uploadTicket.isValid() == false)
				return false;

			result._bufferView._buffer = result._uploadBuffer.get();
			result._bufferView._sizeInBytes = desc._width;
			result._bufferView._strideInBytes = strideInBytes;
			return true;
		}

		static bool createIndexBufferResource(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const Vector<uint32>& data
			, IndexBufferResource& result
		)
		{
			if (data.empty() || data.size() > UINT32_MAX / sizeof(uint32))
			{
				KEYH_ASSERT(false, "Index data must contain elements and fit in an RHI buffer.");
				return false;
			}

			RhiBufferDesc desc;
			desc._width = static_cast<uint32>(data.size() * sizeof(uint32));
			desc._dimension = EResourceDimension::Buffer;
			result._uploadBuffer = rhiDevice->createBuffer(desc, EHeapType::Upload);
			if (result._uploadBuffer == nullptr)
				return false;

			void* mappedData = result._uploadBuffer->map();
			if (mappedData == nullptr)
				return false;
			memcpy(mappedData, data.data(), desc._width);
			result._uploadBuffer->unmap();

			result._defaultBuffer = rhiDevice->createBuffer(desc, EHeapType::Default);
			if (result._defaultBuffer == nullptr)
				return false;

			result._uploadTicket = uploadManager->requestBufferUpload(result._uploadBuffer.get(), result._defaultBuffer.get(), desc._width);
			if (result._uploadTicket.isValid() == false)
				return false;

			result._bufferView._buffer = result._uploadBuffer.get();
			result._bufferView._sizeInBytes = desc._width;
			result._bufferView._format = EIndexFormat::UInt32;
			return true;
		}
	}

	MeshManager::MeshManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: ReflectiveResourceLoader<MeshBinaryData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
	{
	}

	void MeshManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, MeshBinaryData* resource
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
		VertexBufferResource vertexResource;
		if (createVertexBufferResource(_rhiDevice, _uploadManager, resource->_vertices, sizeof(Vertex), vertexResource) == false)
			return;
		vertexResources.push_back(keyh::move(vertexResource));

		// Texture Coordinates
		if (resource->_textureCoordinates.empty() == false)
		{
			VertexBufferResource textureCoordinateResource;
			if (createVertexBufferResource(_rhiDevice, _uploadManager, resource->_textureCoordinates,
				sizeof(TextureCoordinate) * resource->_uvChannelCount, textureCoordinateResource) == false)
				return;
			vertexResources.push_back(keyh::move(textureCoordinateResource));
		}

		// Vertex Colors
		if (resource->_vertexColors.empty() == false)
		{
			VertexBufferResource vertexColorResource;
			if (createVertexBufferResource(_rhiDevice, _uploadManager, resource->_vertexColors,
				sizeof(VertexColor) * resource->_vertexColorChannelCount, vertexColorResource) == false)
				return;
			vertexResources.push_back(keyh::move(vertexColorResource));
		}

		// Bone Weights
		if (resource->_boneWeights.empty() == false)
		{
			VertexBufferResource boneWeightResource;
			const uint32 strideInBytes = static_cast<uint32>(sizeof(BoneWeight) * (resource->_boneWeights.size() / vertexCount));
			if (createVertexBufferResource(_rhiDevice, _uploadManager, resource->_boneWeights, strideInBytes, boneWeightResource) == false)
				return;
			vertexResources.push_back(keyh::move(boneWeightResource));
		}
		
		// Indices
		IndexBufferResource indexResource;
		if (resource->_indices.empty() == false)
		{
			if (createIndexBufferResource(_rhiDevice, _uploadManager, resource->_indices, indexResource) == false)
				return;
		}

		_vertexBufferResources.insert(resourceName, keyh::move(vertexResources));
		if (indexResource._uploadBuffer != nullptr)
			_indexBufferResources.insert(resourceName, keyh::move(indexResource));
	}

	void MeshManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, MeshBinaryData* resource
	)
	{
		_vertexBufferResources.remove(resourceName);
		_indexBufferResources.remove(resourceName);
	}
}
