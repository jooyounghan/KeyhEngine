#include "UISystemPch.h"
#include "UIViewManager.h"
#include "UIConstant.h"

#include "UIViewDefinition.h"
#include "UIViewData.h"

#include "UIViewElementDataBuilder.h"

namespace keyh
{
	static bool validateViewElementDefinition(const UIViewElementDefinition& element)
	{
		if (UIViewElementDataBuilder::isSupportedType(element.getType()) == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Unsupported UI element type[%s]", element.getType().c_str());
			return false;
		}

		for (const UIViewElementDefinition& child : element.getChildren())
		{
			if (validateViewElementDefinition(child) == false)
			{
				return false;
			}
		}
		return true;
	}

	UIViewManager::UIViewManager(const Vector<StaticStringA>& uiViewDirectories)
		: JsonReflectObjectLoader(uiViewDirectories)
	{
		importReflectObjectFiles<UIViewDefinition>(".json");
	}

	const UIViewData* UIViewManager::getViewData(const FlyweightStringA& viewName) const
	{
		HashMap<FlyweightStringA, Ptr<UIViewData>>::ConstFindResult findResult = _viewDatas.find(viewName);
		if (findResult.isFound() == false)
		{
			return nullptr;
		}
		return findResult.value()->get();
	}

	void UIViewManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		if (reflectObject == nullptr)
		{
			KEYH_ASSERT_DEV(false, "UIViewDefinition import requires a valid reflected object.");
			return;
		}

		if (_viewDatas.find(reflectObjectName).isFound() == true)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Duplicate UI view name[%s]", reflectObjectName.c_str());
			return;
		}

		const UIViewDefinition* definition = static_cast<const UIViewDefinition*>(reflectObject);
		if (validateViewElementDefinition(definition->getRoot()) == false)
			return;

		Ptr<UIViewData> viewData = makePtr<UIViewData>();
		RuntimeBuilder::build<UIViewDefinition, UIViewData>(*definition, *viewData.get());

		if (viewData->getRoot() == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI view root creation failed[%s]", reflectObjectName.c_str());
			return;
		}

		_viewDatas.insert(reflectObjectName, keyh::move(viewData));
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
		if (rootData == nullptr)
		{
			return;
		}
		RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(root, *rootData.get());
		binaryData._root = keyh::move(rootData);
	}

	template<>
	void RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(const UIViewElementDefinition& rawData, UIViewElementData& binaryData)
	{
		const Vector<UIViewElementDefinition>& children = rawData.getChildren();
		for (const UIViewElementDefinition& child : children)
		{
			Ptr<UIViewElementData> childData = UIViewElementDataBuilder::build(child.getType(), child.getProperties());
			if (childData == nullptr)
			{
				continue;
			}
			RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(child, *childData.get());
			binaryData._children.push_back(keyh::move(childData));
		}
	}
}
#pragma endregion
