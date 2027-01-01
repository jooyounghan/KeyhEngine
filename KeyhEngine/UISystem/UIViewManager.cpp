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
		: IReflectObjectImporter(uiViewDirectories, "ForceRebuildUI")
	{
		importReflectObjectFiles<UIViewDefinition, UIViewData>(".json", ".kui");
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

	bool UIViewManager::updateLayout(const FlyweightStringA& viewName, float viewportWidth, float viewportHeight)
	{
		HashMap<FlyweightStringA, Ptr<UIViewData>>::FindResult findResult = _viewDatas.find(viewName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Cannot update layout because UI view [%s] was not loaded.", viewName.c_str());
			return false;
		}
		UIViewData* viewData = findResult.value()->get();
		return viewData != nullptr && viewData->updateLayout(viewportWidth, viewportHeight);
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

		UIViewData* imported = static_cast<UIViewData*>(reflectObject);
		if (imported->getRoot() == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI view root creation failed[%s]", reflectObjectName.c_str());
			return;
		}
		Ptr<UIViewData> viewData = makePtr<UIViewData>(keyh::move(*imported));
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
		if (validateViewElementDefinition(root) == false)
			return;
		Ptr<UIViewElementData> rootData = UIViewElementDataBuilder::build(root);
		if (rootData == nullptr)
			return;
		binaryData._root = keyh::move(rootData);
	}
}
#pragma endregion
