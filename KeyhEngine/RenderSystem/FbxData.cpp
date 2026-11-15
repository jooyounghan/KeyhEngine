#include "RenderSystemPch.h"
#include "FbxData.h"

namespace keyh
{
	namespace
	{
		float3 toFloat3(const aiVector3D& value)
		{
			return float3(value.x, value.y, value.z);
		}

		Matrix toMatrix(const aiMatrix4x4& value)
		{
			const float elements[16] = {
				value.a1, value.a2, value.a3, value.a4,
				value.b1, value.b2, value.b3, value.b4,
				value.c1, value.c2, value.c3, value.c4,
				value.d1, value.d2, value.d3, value.d4
			};
			return Matrix(elements);
		}

		void loadMesh(const aiMesh& source, FbxData::Mesh& destination)
		{
			destination._name = StaticStringA(source.mName.C_Str());
			destination._materialIndex = source.mMaterialIndex;
			destination._hasNormals = source.HasNormals();
			destination._hasTangents = source.HasTangentsAndBitangents();

			for (uint32 channel = 0; channel < FbxData::kTextureCoordinateChannelCount; ++channel)
				destination._textureCoordinateComponents[channel] = source.HasTextureCoords(channel) ? source.mNumUVComponents[channel] : 0;
			for (uint32 channel = 0; channel < FbxData::kColorChannelCount; ++channel)
				destination._hasColors[channel] = source.HasVertexColors(channel);

			destination._vertices.reserve(source.mNumVertices);
			for (uint32 vertexIndex = 0; vertexIndex < source.mNumVertices; ++vertexIndex)
			{
				FbxData::Vertex vertex;
				FbxData::TextureCoordinate textureCoordinate;
				FbxData::VertexColor vertexColor;

				vertex._position = toFloat3(source.mVertices[vertexIndex]);

				if (destination._hasNormals)
					vertex._normal = toFloat3(source.mNormals[vertexIndex]);

				if (destination._hasTangents)
				{
					vertex._tangent= toFloat3(source.mTangents[vertexIndex]);
					vertex._bitangent = toFloat3(source.mBitangents[vertexIndex]);
				}

				for (uint32 channel = 0; channel < FbxData::kTextureCoordinateChannelCount; ++channel)
				{
					if (destination._textureCoordinateComponents[channel] != 0)
					{
						float3 uv = toFloat3(source.mTextureCoords[channel][vertexIndex]);
						textureCoordinate._uv[channel] = float2(uv._x, uv._y);
					}
				}
				for (uint32 channel = 0; channel < FbxData::kColorChannelCount; ++channel)
				{
					if (destination._hasColors[channel])
					{
						const aiColor4D& color = source.mColors[channel][vertexIndex];
						vertexColor._color[channel] = float4(color.r, color.g, color.b, color.a);
					}
				}
				destination._vertices.push_back(vertex);
				destination._textureCoordinates.push_back(textureCoordinate);
				destination._vertexColors.push_back(vertexColor);
			}

			destination._indices.reserve(source.mNumFaces * 3);
			for (uint32 faceIndex = 0; faceIndex < source.mNumFaces; ++faceIndex)
			{
				const aiFace& face = source.mFaces[faceIndex];
				if (face.mNumIndices != 3)
					continue;
				for (uint32 index = 0; index < 3; ++index)
					destination._indices.push_back(face.mIndices[index]);
			}

			destination._bones.reserve(source.mNumBones);
			for (uint32 boneIndex = 0; boneIndex < source.mNumBones; ++boneIndex)
			{
				const aiBone& sourceBone = *source.mBones[boneIndex];
				FbxData::Bone& bone = destination._bones.emplace_back();
				bone._name = StaticStringA(sourceBone.mName.C_Str());
				bone._offsetMatrix = toMatrix(sourceBone.mOffsetMatrix);
				bone._weights.reserve(sourceBone.mNumWeights);
				for (uint32 weightIndex = 0; weightIndex < sourceBone.mNumWeights; ++weightIndex)
				{
					const aiVertexWeight& sourceWeight = sourceBone.mWeights[weightIndex];
					FbxData::VertexWeight weight;
					weight._vertexIndex = sourceWeight.mVertexId;
					weight._weight = sourceWeight.mWeight;
					bone._weights.push_back(weight);
				}
			}
		}

		void loadMaterial(const aiMaterial& source, FbxData::Material& destination)
		{
			aiString name;
			if (source.Get(AI_MATKEY_NAME, name) == AI_SUCCESS)
				destination._name = StaticStringA(name.C_Str());

			aiColor3D color;
			if (source.Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
				destination._diffuseColor = float3(color.r, color.g, color.b);
			if (source.Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
				destination._specularColor = float3(color.r, color.g, color.b);
			if (source.Get(AI_MATKEY_COLOR_EMISSIVE, color) == AI_SUCCESS)
				destination._emissiveColor = float3(color.r, color.g, color.b);
			source.Get(AI_MATKEY_OPACITY, destination._opacity);
			source.Get(AI_MATKEY_SHININESS, destination._shininess);

			for (uint32 typeIndex = aiTextureType_DIFFUSE; typeIndex <= aiTextureType_UNKNOWN; ++typeIndex)
			{
				const aiTextureType type = static_cast<aiTextureType>(typeIndex);
				const uint32 textureCount = source.GetTextureCount(type);
				for (uint32 textureIndex = 0; textureIndex < textureCount; ++textureIndex)
				{
					aiString path;
					if (source.GetTexture(type, textureIndex, &path) != AI_SUCCESS)
						continue;
					FbxData::Texture& texture = destination._textures.emplace_back();
					texture._type = typeIndex;
					texture._path = StaticStringA(path.C_Str());
				}
			}
		}

		uint32 loadNode(const aiNode& source, int32 parentIndex, FbxData& destination)
		{
			const uint32 nodeIndex = static_cast<uint32>(destination._nodes.size());
			FbxData::Node& node = destination._nodes.emplace_back();
			node._name = StaticStringA(source.mName.C_Str());
			node._parentIndex = parentIndex;
			node._localTransform = toMatrix(source.mTransformation);
			node._meshIndices.reserve(source.mNumMeshes);
			for (uint32 meshIndex = 0; meshIndex < source.mNumMeshes; ++meshIndex)
				node._meshIndices.push_back(source.mMeshes[meshIndex]);

			for (uint32 childIndex = 0; childIndex < source.mNumChildren; ++childIndex)
			{
				const uint32 loadedIndex = loadNode(*source.mChildren[childIndex], static_cast<int32>(nodeIndex), destination);
				destination._nodes[nodeIndex]._childIndices.push_back(loadedIndex);
			}
			return nodeIndex;
		}

		void loadAnimation(const aiAnimation& source, FbxData::Animation& destination)
		{
			destination._name = StaticStringA(source.mName.C_Str());
			destination._duration = source.mDuration;
			destination._ticksPerSecond = source.mTicksPerSecond;
			destination._channels.reserve(source.mNumChannels);
			for (uint32 channelIndex = 0; channelIndex < source.mNumChannels; ++channelIndex)
			{
				const aiNodeAnim& sourceChannel = *source.mChannels[channelIndex];
				FbxData::AnimationChannel& channel = destination._channels.emplace_back();
				channel._nodeName = StaticStringA(sourceChannel.mNodeName.C_Str());
				channel._positionKeys.reserve(sourceChannel.mNumPositionKeys);
				for (uint32 keyIndex = 0; keyIndex < sourceChannel.mNumPositionKeys; ++keyIndex)
				{
					const aiVectorKey& sourceKey = sourceChannel.mPositionKeys[keyIndex];
					FbxData::VectorKey key;
					key._time = sourceKey.mTime;
					key._value = toFloat3(sourceKey.mValue);
					channel._positionKeys.push_back(key);
				}
				channel._rotationKeys.reserve(sourceChannel.mNumRotationKeys);
				for (uint32 keyIndex = 0; keyIndex < sourceChannel.mNumRotationKeys; ++keyIndex)
				{
					const aiQuatKey& sourceKey = sourceChannel.mRotationKeys[keyIndex];
					FbxData::RotationKey key;
					key._time = sourceKey.mTime;
					key._value = Quaternion(sourceKey.mValue.x, sourceKey.mValue.y, sourceKey.mValue.z, sourceKey.mValue.w);
					channel._rotationKeys.push_back(key);
				}
				channel._scalingKeys.reserve(sourceChannel.mNumScalingKeys);
				for (uint32 keyIndex = 0; keyIndex < sourceChannel.mNumScalingKeys; ++keyIndex)
				{
					const aiVectorKey& sourceKey = sourceChannel.mScalingKeys[keyIndex];
					FbxData::VectorKey key;
					key._time = sourceKey.mTime;
					key._value = toFloat3(sourceKey.mValue);
					channel._scalingKeys.push_back(key);
				}
			}
		}
	}

	Ptr<FbxData> FbxData::loadFromFile(
		const StaticStringA& directory
		, const utf8* fileName
		, const utf8* fileExtension
	)
	{
		if (fileName == nullptr || fileExtension == nullptr || fileName[0] == '\0' || fileExtension[0] == '\0')
			return Ptr<FbxData>();

		const bool hasDot = fileExtension[0] == '.';
		if (directory.length() + StrUtil::strlen(fileName) + StrUtil::strlen(fileExtension) + (hasDot ? 2 : 3) >= kMaxPathLength)
			return Ptr<FbxData>();

		StaticBufferA<kMaxPathLength> path;
		path.format(hasDot ? "%s\\%s%s" : "%s\\%s.%s", directory.c_str(), fileName, fileExtension);

		Assimp::Importer importer;
		const aiScene* scene = importer.ReadFile(path.getBuffer(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_SortByPType);
		if (scene == nullptr || scene->mRootNode == nullptr)
			return Ptr<FbxData>();

		Ptr<FbxData> result = makePtr<FbxData>();
		result->_materials.reserve(scene->mNumMaterials);
		for (uint32 materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex)
			loadMaterial(*scene->mMaterials[materialIndex], result->_materials.emplace_back());

		result->_meshes.reserve(scene->mNumMeshes);
		for (uint32 meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex)
			loadMesh(*scene->mMeshes[meshIndex], result->_meshes.emplace_back());

		loadNode(*scene->mRootNode, -1, *result.get());
		result->_animations.reserve(scene->mNumAnimations);
		for (uint32 animationIndex = 0; animationIndex < scene->mNumAnimations; ++animationIndex)
			loadAnimation(*scene->mAnimations[animationIndex], result->_animations.emplace_back());
		return result;
	}
}
