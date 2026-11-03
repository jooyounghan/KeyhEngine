#include "UISystemPch.h"
#include "UIViewManager.h"
#include "UIConstant.h"

namespace keyh
{
	UIViewManager::UIViewManager(const Vector<StaticStringA>& uiViewDirectories)
		: IReflectObjectManager(uiViewDirectories, kForceRebuildUI)
	{
		importReflectObjectFiles<int, int>(
			""
			, ""
		);
	}

	void UIViewManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
	
	}
}
