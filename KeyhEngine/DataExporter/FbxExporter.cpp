#include "FbxExporter.h"

#include "FbxData.h"
#include "MeshData.h"

namespace keyh
{
	struct VertexInfluences
	{
		uint16 _boneIndices[FbxData::kMaxBoneInfluences] = {};
		float _weights[FbxData::kMaxBoneInfluences] = {};
	};

	struct CalculatedTangent
	{
		float3 _direction = float3::Zero;
		float _handedness = 1.0f;
	};

	static void calculateTangents(const FbxData::Mesh& source, Vector<CalculatedTangent>& tangents)
	{
		const size_t vertexCount = source._vertices.size();
		if (source._textureCoordinates.size() != vertexCount
			|| source._textureCoordinateComponents[0] < 2
			|| source._indices.size() < 3)
			return;

		Vector<float3> tangentSums;
		Vector<float3> bitangentSums;
		tangentSums.resize(vertexCount);
		bitangentSums.resize(vertexCount);

		for (size_t indexOffset = 0; indexOffset + 2 < source._indices.size(); indexOffset += 3)
		{
			const uint32 index0 = source._indices[indexOffset];
			const uint32 index1 = source._indices[indexOffset + 1];
			const uint32 index2 = source._indices[indexOffset + 2];
			if (index0 >= vertexCount || index1 >= vertexCount || index2 >= vertexCount)
			{
				KEYH_ASSERT(false, "Tangent calculation indices must reference existing mesh vertices.");
				continue;
			}

			const float3 edge1 = source._vertices[index1]._position - source._vertices[index0]._position;
			const float3 edge2 = source._vertices[index2]._position - source._vertices[index0]._position;
			const float2 uv0 = source._textureCoordinates[index0]._uv[0];
			const float2 uv1 = source._textureCoordinates[index1]._uv[0];
			const float2 uv2 = source._textureCoordinates[index2]._uv[0];
			const float deltaU1 = uv1._x - uv0._x;
			const float deltaV1 = uv1._y - uv0._y;
			const float deltaU2 = uv2._x - uv0._x;
			const float deltaV2 = uv2._y - uv0._y;
			const float determinant = deltaU1 * deltaV2 - deltaU2 * deltaV1;

			if (MathUtil::isEqual(determinant, 0.0f))
				continue;

			const float inverseDeterminant = 1.0f / determinant;
			const float3 tangent = (edge1 * deltaV2 - edge2 * deltaV1) * inverseDeterminant;
			const float3 bitangent = (edge2 * deltaU1 - edge1 * deltaU2) * inverseDeterminant;
			tangentSums[index0] += tangent;
			tangentSums[index1] += tangent;
			tangentSums[index2] += tangent;
			bitangentSums[index0] += bitangent;
			bitangentSums[index1] += bitangent;
			bitangentSums[index2] += bitangent;
		}

		tangents.resize(vertexCount);
		for (size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
		{
			float3 tangent = tangentSums[vertexIndex];
			if (source._hasNormals)
			{
				float3 normal = source._vertices[vertexIndex]._normal;
				const float normalLengthSquared = normal.lengthSquared();
				if (MathUtil::isGreater(normalLengthSquared, 0.f))
				{
					normal = normal / sqrtf(normalLengthSquared);
					tangent = tangent - normal * tangent.dot(normal);
					if (normal.cross(tangent).dot(bitangentSums[vertexIndex]) < 0.0f)
						tangents[vertexIndex]._handedness = -1.0f;
				}
			}

			const float tangentLengthSquared = tangent.lengthSquared();
			if (MathUtil::isGreater(tangentLengthSquared, 0.f))
				tangent = tangent / sqrtf(tangentLengthSquared);

			tangents[vertexIndex]._direction = tangent;
		}
	}

	static MeshData buildMesh(const FbxData::Mesh& source)
	{
		const size_t vertexCount = source._vertices.size();
		KEYH_ASSERT(source._textureCoordinates.size() == vertexCount, "Each mesh vertex must have a matching texture coordinate record before conversion.");
		KEYH_ASSERT(source._vertexColors.size() == vertexCount, "Each mesh vertex must have a matching vertex color record before conversion.");
		KEYH_ASSERT(source._hasTangents == false || source._hasNormals, "Mesh tangents require normals before conversion.");
		KEYH_ASSERT(source._bones.size() <= 65536, "The mesh bone count exceeds the 16-bit bone index range.");

		MeshDataBuilder builder;
		uint8 uvChannelCount = 0;
		for (uint32 channel = 0; channel < FbxData::kTextureCoordinateChannelCount; ++channel)
		{
			if (source._textureCoordinateComponents[channel] != 0)
				uvChannelCount = static_cast<uint8>(channel + 1);
		}
		builder.setUvChannelCount(uvChannelCount);
		uint8 vertexColorChannelCount = 0;
		for (uint32 channel = 0; channel < FbxData::kColorChannelCount; ++channel)
		{
			if (source._hasColors[channel])
				vertexColorChannelCount = static_cast<uint8>(channel + 1);
		}
		builder.setVertexColorChannelCount(vertexColorChannelCount);

		Vector<CalculatedTangent> calculatedTangents;
		if (source._hasTangents == false)
			calculateTangents(source, calculatedTangents);

		builder.reserveVertices(vertexCount);
		builder.reserveTextureCoordinates(vertexCount * uvChannelCount);
		builder.reserveVertexColors(vertexCount * vertexColorChannelCount);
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
			else if (calculatedTangents.empty() == false)
			{
				const CalculatedTangent& tangent = calculatedTangents[vertexIndex];
				binaryVertex._tangent = half4(tangent._direction._x, tangent._direction._y, tangent._direction._z, tangent._handedness);
			}
			builder.addVertex(binaryVertex);

			for (uint32 channel = 0; channel < uvChannelCount; ++channel)
			{
				TextureCoordinate coordinate;
				if (source._textureCoordinateComponents[channel] != 0)
					coordinate._uv = half2(source._textureCoordinates[vertexIndex]._uv[channel]);
				builder.addTextureCoordinate(coordinate);
			}
			for (uint32 channel = 0; channel < vertexColorChannelCount; ++channel)
			{
				VertexColor color;
				if (source._hasColors[channel])
					color._color = half4(source._vertexColors[vertexIndex]._color[channel]);
				builder.addVertexColor(color);
			}
		}

		builder.reserveIndices(source._indices.size());
		for (uint32 index : source._indices)
		{
			KEYH_ASSERT(index < vertexCount, "Mesh indices must reference an existing vertex before conversion.");
			builder.addIndex(index);
		}

		if (source._bones.empty() == false)
		{
			Vector<VertexInfluences> influences;
			influences.resize(vertexCount);
			builder.reserveBoneMatrices(source._bones.size());
			for (size_t boneIndex = 0; boneIndex < source._bones.size(); ++boneIndex)
			{
				const FbxData::Bone& bone = source._bones[boneIndex];
				builder.addBoneMatrix(bone._offsetMatrix);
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

			builder.reserveBoneWeights(vertexCount * FbxData::kMaxBoneInfluences);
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
					builder.addBoneWeight(binaryWeight);
				}
			}
		}

		return builder.build();
	}

	void FbxConverter::exportMeshData(const FbxData& source, const StaticStringA& exportDirectory)
	{
		const Vector<FbxData::Mesh>& meshes = source._meshes;
		for (const FbxData::Mesh& mesh : meshes)
		{
			MeshData meshData = buildMesh(mesh);

			StaticBufferA<kMaxPathLength> meshFilePathBuffer;
			meshFilePathBuffer.format("%s\\%s.mesh", exportDirectory.c_str(), mesh._name.c_str());

			ReflectSerializer::serializeToBinary(meshFilePathBuffer.getBuffer(), &meshData);
		}
	}
}
