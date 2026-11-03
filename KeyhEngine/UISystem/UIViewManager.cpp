#include "UISystemPch.h"
#include "UIViewManager.h"
#include "UIConstant.h"

#include "UIViewDefinition.h"
#include "UIViewData.h"

#include "UIViewElementDataBuilder.h"

namespace keyh
{
	UIViewManager::UIViewManager(const Vector<StaticStringA>& uiViewDirectories)
		: IReflectObjectManager(uiViewDirectories, kForceRebuildUI)
	{
		importReflectObjectFiles<UIViewDefinition, UIViewData>(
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

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<UIViewDefinition, UIViewData>(const UIViewDefinition& rawData, UIViewData& binaryData)
	{
		const UIViewElementDefinition& root = rawData.getRoot();
		Ptr<UIViewElementData> rootData = UIViewElementDataBuilder::build(root.getType(), root.getProperties());
		binaryData._root = keyh::move(rootData);

		RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(root, *rootData.get());
	}

	template<>
	void RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(const UIViewElementDefinition& rawData, UIViewElementData& binaryData)
	{
		const Vector<UIViewElementDefinition>& children = rawData.getChildren();
		for (const UIViewElementDefinition& child : children)
		{
			Ptr<UIViewElementData> childData = UIViewElementDataBuilder::build(child.getType(), child.getProperties());
			binaryData._children.push_back(keyh::move(childData));

			RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(child, *childData.get());
		}
	}
}
#pragma endregion