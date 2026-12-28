#include "FbxExporter.h"

#include "FbxData.h"
#include "FileUtil.h"

#include "EmitterData.h"
#include "Material.h"

using namespace keyh;

void exportEmitterData()
{
	const keyh::StaticStringA exportDirectory("C:\\Users\\rsfnq\\OneDrive\\Desktop\\Project\\KeyhEngine\\ProjectResource_Main\\Effect\\Emitter");

	keyh::EmitterData emitterData;
	emitterData._simulationMaterial = makePtr<Material>();
	emitterData._simulationMaterial->_materialName = FlyweightStringA("EffectSimulation_Default");

	emitterData._renderMaterial = makePtr<Material>();
	emitterData._renderMaterial->_materialName = FlyweightStringA("EffectRender_Default");

	EmitterSpawnData& emitterSpawnData = emitterData._emitterSpawnData;
	emitterSpawnData._spawnCountRange = half2(1.f, 100.f);
	emitterSpawnData._particleLifeTimeRange = half2(0.5f, 2.f);
	emitterSpawnData._spawnTimeRange = half2(0.f, 0.f);
	emitterSpawnData._spawnDelayRange = half2(0.f, 0.f);
	emitterSpawnData._spawnTermRange = half2(0.5f, 2.f);
	emitterSpawnData._loopCount = 0;
	emitterSpawnData._spawnType = EmitterSpawnType::SpawnByTime;
	emitterSpawnData._geometryType = EmitterGeometryType::Quad;
	emitterSpawnData._spawnVolumeType = keyh::EmitterSpawnVolumeType::Cube;
	emitterSpawnData._spawnVolumeParams = keyh::float4(1.f, 2.f, 3.f, 4.f);

	EmitterRenderData& emitterRenderData = emitterData._emitterRenderData;
	emitterRenderData._baseColor = sRGB(255, 255, 255);
	emitterRenderData._emissiveColor = sRGB(0, 0, 0);
	emitterRenderData._emissiveBrightness = 1.f;
	emitterRenderData._baseTexture._textureData._textureName = FlyweightStringA("Effect\\Texture\\explosion_sprites");
	emitterRenderData._baseTexture._columns = 5;
	emitterRenderData._baseTexture._rows = 5;
	emitterRenderData._baseTexture._isFrameBlendingEnabled = true;

	StaticBufferA<kMaxPathLength> effectFilePathBuffer;
	effectFilePathBuffer.format("%s\\%s.emitter", exportDirectory.c_str(), "TestEmitter");

	StaticBufferA<kMaxPathLength> jsonEffectFilePathBuffer;
	jsonEffectFilePathBuffer.format("%s\\%s.json", exportDirectory.c_str(), "TestEmitter");

	ReflectSerializer::serializeToBinary(effectFilePathBuffer.getBuffer(), &emitterData);
	ReflectSerializer::serializeToJson(jsonEffectFilePathBuffer.getBuffer(), &emitterData);

	printf("TestEmitter export completed successfully.\n");
}

void exportFbxFiles()
{
	const keyh::StaticStringA sourceDirectory("C:\\Users\\rsfnq\\OneDrive\\Desktop\\Project\\KeyhEngine\\ResourceRaw");
	const keyh::StaticStringA exportDirectory("C:\\Users\\rsfnq\\OneDrive\\Desktop\\Project\\KeyhEngine\\ProjectResource_Main\\Mesh");

	if (keyh::FileUtil::isDirectoryExist(sourceDirectory.c_str()) == false)
		return;

	const keyh::Vector<keyh::FileEntry> fbxFiles = keyh::FileUtil::getFileList(sourceDirectory.c_str(), ".fbx");
	if (fbxFiles.empty())
		return;

	if (keyh::FileUtil::createDirectories(exportDirectory.c_str()) == false)
		return;

	for (const keyh::FileEntry& fbxFile : fbxFiles)
	{
		keyh::Ptr<keyh::FbxData> fbxData = keyh::FbxData::loadFromFile(sourceDirectory, fbxFile._fileStem.c_str(), fbxFile._fileExtension.c_str());
		if (fbxData == nullptr)
			return;

		printf("Exporting FBX file: %s\n", fbxFile._fileStem.c_str());
		keyh::FbxConverter::exportMeshData(*fbxData.get(), exportDirectory);
	}

	printf("FBX export completed successfully.\n");
}

int main()
{

	exportEmitterData();
	//exportFbxFiles();

	return 0;
}
