#include "RhiSystemPch.h"
#include "MaterialLayoutManager.h"
#include "MaterialLayout.h"

namespace keyh
{
	MaterialLayoutManager::MaterialLayoutManager(const Vector<StaticStringA>& materialDirectories)
		: IReflectObjectManager(materialDirectories, kForceRebuildMaterialFlag)
	{
		importReflectObjectFiles<MaterialLayout>(kMaterialLayoutRawExtension, kMaterialLayoutBinaryExtension);
	}
}