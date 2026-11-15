#include "FbxExporter.h"

#include "FbxData.h"
#include "MeshBinaryData.h"

namespace keyh
{
	struct VertexInfluences
	{
		uint16 _boneIndices[FbxData::kMaxBoneInfluences] = {};
		float _weights[FbxData::kMaxBoneInfluences] = {};
	};

	namespace
	{
		void buildMesh(const FbxData::Mesh& source, MeshBinaryData& destination)
		{
			const size_t vertexCount = source._vertices.size();
			KEYH_ASSERT(source._textureCoordinates.size() == vertexCount, "Each mesh vertex must have a matching texture coordinate record before conversion.");
			KEYH_ASSERT(source._vertexColors.size() == vertexCount, "Each mesh vertex must have a matching vertex color record before conversion.");
			KEYH_ASSERT(source._hasTangents == false || source._hasNormals, "Mesh tangents require normals before conversion.");
			KEYH_ASSERT(source._bones.size() <= 65536, "The mesh bone count exceeds the 16-bit bone index range.");

			MeshBinaryData result;
			for (uint32 channel = 0; channel < FbxData::kTextureCoordinateChannelCount; ++channel)
			{
				if (source._textureCoordinateComponents[channel] != 0)
					result._uvChannelCount = static_cast<uint8>(channel + 1);
			}
			for (uint32 channel = 0; channel < FbxData::kColorChannelCount; ++channel)
			{
				if (source._hasColors[channel])
					result._vertexColorChannelCount = static_cast<uint8>(channel + 1);
			}

			result._vertices.reserve(vertexCount);
			result._textureCoordinates.reserve(vertexCount * result._uvChannelCount);
			result._vertexColors.reserve(vertexCount * result._vertexColorChannelCount);
			for (size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
			{
				const FbxData::Vertex& vertex = source._vertices[vertexIndex];
				Vertex binaryVertex;
				binaryVertex._position = half4(vertex._position._x, vertex._position._y, vertex._position._z, 1.0f);
				if (source._hasNormals)
					binaryVertex._normal = half4(vertex._normal._x, vertex._normal._y, vertex._normal._z, 0.0f);
				if (source._hasTangents)
				{
					const float handedness = vertex._normal.cross(vertex._tangent).dot(vertex._bitangent) < 0.0f ? -1.0f : 1.0f;
					binaryVertex._tangent = half4(vertex._tangent._x, vertex._tangent._y, vertex._tangent._z, handedness);
				}
				result._vertices.push_back(binaryVertex);

				for (uint32 channel = 0; channel < result._uvChannelCount; ++channel)
				{
					TextureCoordinate coordinate;
					if (source._textureCoordinateComponents[channel] != 0)
						coordinate._uv = half2(source._textureCoordinates[vertexIndex]._uv[channel]);
					result._textureCoordinates.push_back(coordinate);
				}
				for (uint32 channel = 0; channel < result._vertexColorChannelCount; ++channel)
				{
					VertexColor color;
					if (source._hasColors[channel])
						color._color = half4(source._vertexColors[vertexIndex]._color[channel]);
					result._vertexColors.push_back(color);
				}
			}

			result._indices.reserve(source._indices.size());
			for (uint32 index : source._indices)
			{
				KEYH_ASSERT(index < vertexCount, "Mesh indices must reference an existing vertex before conversion.");
				result._indices.push_back(index);
			}

			if (source._bones.empty() == false)
			{
				Vector<VertexInfluences> influences;
				influences.resize(vertexCount);
				result._boneMatrices.reserve(source._bones.size());
				for (size_t boneIndex = 0; boneIndex < source._bones.size(); ++boneIndex)
				{
					const FbxData::Bone& bone = source._bones[boneIndex];
					result._boneMatrices.push_back(bone._offsetMatrix);
					for (const FbxData::VertexWeight& weight : bone._weights)
					{
						KEYH_ASSERT(weight._vertexIndex < vertexCount, "Bone weights must reference an existing mesh vertex before conversion.");
						if (weight._weight <= 0.0f)
							continue;
						VertexInfluences& vertexInfluences = influences[weight._vertexIndex];
						for (uint32 influenceIndex = 0; influenceIndex < FbxData::kMaxBoneInfluences; ++influenceIndex)
						{
							if (weight._weight <= vertexInfluences._weights[influenceIndex])
								continue;
							for (uint32 moveIndex = FbxData::kMaxBoneInfluences - 1; moveIndex > influenceIndex; --moveIndex)
							{
								vertexInfluences._boneIndices[moveIndex] = vertexInfluences._boneIndices[moveIndex - 1];
								vertexInfluences._weights[moveIndex] = vertexInfluences._weights[moveIndex - 1];
							}
							vertexInfluences._boneIndices[influenceIndex] = static_cast<uint16>(boneIndex);
							vertexInfluences._weights[influenceIndex] = weight._weight;
							break;
						}
					}
				}

				result._boneWeights.reserve(vertexCount * FbxData::kMaxBoneInfluences);
				for (size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
				{
					const VertexInfluences& vertexInfluences = influences[vertexIndex];
					float weightSum = 0.0f;
					for (uint32 influenceIndex = 0; influenceIndex < FbxData::kMaxBoneInfluences; ++influenceIndex)
						weightSum += vertexInfluences._weights[influenceIndex];
					KEYH_ASSERT(weightSum > 0.0f, "Every skeletal mesh vertex must have at least one positive bone weight before conversion.");
					for (uint32 influenceIndex = 0; influenceIndex < FbxData::kMaxBoneInfluences; ++influenceIndex)
					{
						BoneWeight binaryWeight;
						binaryWeight._boneIndex = vertexInfluences._boneIndices[influenceIndex];
						binaryWeight._weight = half::fromFloat(vertexInfluences._weights[influenceIndex] / weightSum);
						result._boneWeights.push_back(binaryWeight);
					}
				}
			}

			destination = keyh::move(result);
		}
	}

	void FbxConverter::exportMeshBinaryData(const FbxData& source, const StaticStringA& exportDirectory)
	{
		const Vector<FbxData::Node>& nodes = source._nodes;
		for (const FbxData::Node& node : nodes)
		{
			for (uint32 meshIndex : node._meshIndices)
			{
				KEYH_ASSERT(meshIndex < source._meshes.size(), "Node mesh indices must reference an existing mesh before conversion.");
				const FbxData::Mesh& mesh = source._meshes[meshIndex];
				MeshBinaryData meshBinaryData;
				buildMesh(mesh, meshBinaryData);

				mesh._name;
				StaticBufferA<kMaxPathLength> meshFilePathBuffer;
				meshFilePathBuffer.format("%s\\%s.mesh", exportDirectory.c_str(), mesh._name.c_str());
				ReflectSerializer::serializeToBinary(meshFilePathBuffer.getBuffer(), &meshBinaryData);
			}
		}
	}
}
