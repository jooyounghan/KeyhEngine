#include "UISystemPch.h"
#include "UILayout.h"
#include "UIViewData.h"
#include "UIPropertyName.h"

#include <stdlib.h>
#include <float.h>

namespace keyh
{
	bool UILayout::build(
		const UIViewData& viewData
		, float viewportWidth
		, float viewportHeight
		, Vector<UILayoutElement>& result
	)
	{
		result.clear();
		const UIViewElementData* root = viewData.getRoot();
		if (root == nullptr || viewportWidth < 0.0f || viewportHeight < 0.0f
			|| _finite(viewportWidth) == 0 || _finite(viewportHeight) == 0)
		{
			return false;
		}

		UILayoutRect viewportRect;
		viewportRect._width = viewportWidth;
		viewportRect._height = viewportHeight;
		if (appendElement(*root, viewportRect, true, result) == false)
		{
			result.clear();
			return false;
		}
		return true;
	}

	bool UILayout::appendElement(
		const UIViewElementData& element
		, const UILayoutRect& parentRect
		, bool isRoot
		, Vector<UILayoutElement>& result
	)
	{
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		if (readFloatProperty(element, UIPropertyName::X, 0.0f, x) == false
			|| readFloatProperty(element, UIPropertyName::Y, 0.0f, y) == false
			|| readFloatProperty(element, UIPropertyName::Width, isRoot ? parentRect._width : 0.0f, width) == false
			|| readFloatProperty(element, UIPropertyName::Height, isRoot ? parentRect._height : 0.0f, height) == false)
		{
			return false;

		}
		if (width < 0.0f || height < 0.0f)
		{
			KEYH_ASSERT_DEV(false, "UI Width and Height must be nonnegative.");
			return false;
		}

		UILayoutElement layoutElement;
		layoutElement._element = &element;
		layoutElement._rect._x = parentRect._x + x;
		layoutElement._rect._y = parentRect._y + y;
		layoutElement._rect._width = width;
		layoutElement._rect._height = height;
		result.push_back(layoutElement);

		for (const UIViewElementData* child : element.getChildren())
		{
			if (child == nullptr || appendElement(*child, layoutElement._rect, false, result) == false)
			{
				return false;
			}
		}

		return true;
	}

	bool UILayout::readFloatProperty(
		const UIViewElementData& element
		, const FlyweightStringA& propertyName
		, float defaultValue
		, float& result
	)
	{
		result = defaultValue;
		const HashMap<FlyweightStringA, StaticStringA>& properties = element.getProperties();
		HashMap<FlyweightStringA, StaticStringA>::ConstFindResult findResult = properties.find(propertyName);
		if (findResult.isFound() == false)
		{
			return true;
		}

		const StaticStringA* value = findResult.value();
		utf8* end = nullptr;
		const float parsedValue = strtof(value->c_str(), &end);
		if (end == value->c_str() || *end != '\0' || _finite(parsedValue) == 0)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI property %s requires a finite numeric value.", propertyName.c_str());
			return false;
		}
		result = parsedValue;

		return true;
	}
}
