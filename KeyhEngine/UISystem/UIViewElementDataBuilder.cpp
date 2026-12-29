#include "UISystemPch.h"
#include "UIViewElementDataBuilder.h"
#include "UIViewData.h"
#include "UIViewDefinition.h"

#include "UIConstant.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_DERIVED_BODY(UIButtonControlData, UIViewElementData)

	Ptr<UIViewElementData> UIViewElementDataBuilder::build(const UIViewElementDefinition& definition)
	{
		Ptr<UIViewElementData> element = build(definition.getType(), definition.getProperties());
		if (element == nullptr)
			return nullptr;

		for (const UIViewElementDefinition& child : definition.getChildren())
		{
			Ptr<UIViewElementData> childData = build(child);
			if (childData == nullptr)
				return nullptr;
			element->_children.push_back(keyh::move(childData));
		}
		return element;
	}
	bool UIViewElementDataBuilder::isSupportedType(const FlyweightStringA& typeName)
	{
		return getCreators().find(typeName).isFound();
	}

#pragma region getCreators Define
#define BEGIN_REGISTER_UI_CONTROL_DATA() \
	const UIViewElementDataBuilder::CreatorMap& UIViewElementDataBuilder::getCreators()\
    {   \
        static const CreatorMap creators = []() \
            {   \
                CreatorMap result;

#define END_REGISTER_UI_CONTROL_DATA() \
                return result; \
            }(); \
        return creators; \
    }

#define REGISTER_UI_CONTROL_DATA(typeName, creator) \
    result.insert(FlyweightStringA(typeName), &creator);
#pragma endregion

    Ptr<UIViewElementData> UIViewElementDataBuilder::build(
        const FlyweightStringA& typeName
        , const HashMap<FlyweightStringA, StaticStringA>& properties
    )
    {
        CreatorMap::ConstFindResult findResult = getCreators().find(typeName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UIViewElementData type not found[%s]", typeName.c_str());
			return nullptr;
		}
		const Creator* creator = findResult.value();
		Ptr<UIViewElementData> controlData = (*creator)();
		if (controlData == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UIViewElementData creation failed[%s]", typeName.c_str());
			return nullptr;
		}
		controlData->setType(typeName);

		for (const HashBucket<FlyweightStringA, StaticStringA>& property : properties)
		{
			const FlyweightStringA& propertyName = property.key();
			const StaticStringA& propertyValue = property.value();
			if (controlData->applyProperty(propertyName, propertyValue) == false)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Invalid UI property [%s] on [%s].", propertyName.c_str(), typeName.c_str());
				return nullptr;
			}
		}

        return controlData;
    }

    BEGIN_REGISTER_UI_CONTROL_DATA();
    REGISTER_UI_CONTROL_DATA("Button", createButtonViewElementData);
    REGISTER_UI_CONTROL_DATA("Label", createLabelViewElementData);
    END_REGISTER_UI_CONTROL_DATA();

    Ptr<UIViewElementData> UIViewElementDataBuilder::createButtonViewElementData()
    {
        return makePtr<UIButtonControlData>();
    }
    Ptr<UIViewElementData> UIViewElementDataBuilder::createLabelViewElementData()
    {
        return makePtr<UIButtonControlData>();
    }
}
#include "generated/UIViewElementDataBuilder.reflect_generated.cpp.inl"
