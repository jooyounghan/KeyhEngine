#include "FbxExporter.h"

#include "FbxData.h"
#include "FileUtil.h"

int main()
{
	const keyh::StaticStringA sourceDirectory("C:\\Users\\rsfnq\\OneDrive\\Desktop\\Project\\KeyhEngine\\ResourceRaw");
	const keyh::StaticStringA exportDirectory("C:\\Users\\rsfnq\\OneDrive\\Desktop\\Project\\KeyhEngine\\ProjectResource_Main\\Mesh");

	if (keyh::FileUtil::isDirectoryExist(sourceDirectory.c_str()) == false)
		return 1;

	const keyh::Vector<keyh::FileEntry> fbxFiles = keyh::FileUtil::getFileList(sourceDirectory.c_str(), ".fbx");
	if (fbxFiles.empty())
		return 1;

	if (keyh::FileUtil::createDirectories(exportDirectory.c_str()) == false)
		return 1;

	for (const keyh::FileEntry& fbxFile : fbxFiles)
	{
		keyh::Ptr<keyh::FbxData> fbxData = keyh::FbxData::loadFromFile(sourceDirectory, fbxFile._fileStem.c_str(), fbxFile._fileExtension.c_str());
		if (fbxData == nullptr)
			return 1;

		printf("Exporting FBX file: %s\n", fbxFile._fileStem.c_str());
		keyh::FbxConverter::exportMeshData(*fbxData.get(), exportDirectory);
	}

	printf("FBX export completed successfully.\n");

	return 0;
}
