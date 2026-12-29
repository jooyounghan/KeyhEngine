#pragma once

#include "UIViewData.h"

namespace keyh
{
	struct UILayoutRect
	{
		float _x = 0.0f;
		float _y = 0.0f;
		float _width = 0.0f;
		float _height = 0.0f;
	};

	struct UILayoutElement
	{
		const UIViewElementData*	_element = nullptr;
		UILayoutRect				_rect;
	};

	class UILayout
	{
	public:
		static bool build(
			const UIViewData& viewData
			, float viewportWidth
			, float viewportHeight
			, Vector<UILayoutElement>& result
		);

	private:
		static bool appendElement(
			const UIViewElementData& element
			, const UILayoutRect& parentRect
			, bool isRoot
			, Vector<UILayoutElement>& result
		);
		static bool readFloatProperty(
			const UIViewElementData& element
			, const FlyweightStringA& propertyName
			, float defaultValue
			, float& result
		);
	};
}
