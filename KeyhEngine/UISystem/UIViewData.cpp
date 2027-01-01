#include "UISystemPch.h"
#include "UIViewData.h"

#include "UIConstant.h"
#include "UIPropertyName.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(UITextStyleRun);
	KEYH_REFLECT_DEFINE_BODY(UILayoutRect);
	KEYH_REFLECT_DEFINE_BODY(UILayoutData);
	KEYH_REFLECT_DEFINE_BODY(UIRenderData);
	KEYH_REFLECT_DEFINE_BODY(UIViewElementData);
	KEYH_REFLECT_DEFINE_BODY(UIViewData);

	static bool parseColor(const StaticStringA& value, sRGB& color)
	{
		const size_t length = value.length();
		if ((length != 7 && length != 9) || value.c_str()[0] != '#')
			return false;

		for (size_t index = 1; index < length; ++index)
		{
			const char digit = value.c_str()[index];
			if ((digit >= '0' && digit <= '9') == false
				&& (digit >= 'a' && digit <= 'f') == false
				&& (digit >= 'A' && digit <= 'F') == false)
				return false;
		}

		uint32 rgba = StrUtil::hexToUint<uint32>(value.c_str() + 1);
		if (length == 7)
			rgba = (rgba << 8) | 0xFFu;

		color = sRGB(static_cast<uint8>((rgba >> 24) & 0xFFu), static_cast<uint8>((rgba >> 16) & 0xFFu),
			static_cast<uint8>((rgba >> 8) & 0xFFu), static_cast<uint8>(rgba & 0xFFu));

		return true;
	}

	bool UIViewElementData::applyProperty(const FlyweightStringA& name, const StaticStringA& value)
	{
		const FlyweightStringA propertyValue(value.c_str());

		if (name == UIPropertyName::Id)
			_id = propertyValue;
		else if (name == UIPropertyName::Text)
			_text = value;
		else if (name == UIPropertyName::Font)
		{
			if (value.length() == 0)
				return false;
			_renderData._font = propertyValue;
		}
		else if (name == UIPropertyName::TextSize)
		{
			_renderData._textSize = StrUtil::strToFloat<float>(value.c_str());
			return _renderData._textSize > 0.0f && _renderData._textSize <= FLT_MAX;
		}
		else if (name == UIPropertyName::TextColor)
			return parseColor(value, _renderData._textColor);
		else if (name == UIPropertyName::TextHorizontalAlignment)
		{
			if (propertyValue == UIPropertyValue::Left) _renderData._horizontalAlignment = EUITextHorizontalAlignment::Left;
			else if (propertyValue == UIPropertyValue::Center) _renderData._horizontalAlignment = EUITextHorizontalAlignment::Center;
			else if (propertyValue == UIPropertyValue::Right) _renderData._horizontalAlignment = EUITextHorizontalAlignment::Right;
			else return false;
		}
		else if (name == UIPropertyName::TextVerticalAlignment)
		{
			if (propertyValue == UIPropertyValue::Top) _renderData._verticalAlignment = EUITextVerticalAlignment::Top;
			else if (propertyValue == UIPropertyValue::Center) _renderData._verticalAlignment = EUITextVerticalAlignment::Center;
			else if (propertyValue == UIPropertyValue::Bottom) _renderData._verticalAlignment = EUITextVerticalAlignment::Bottom;
			else return false;
		}
		else if (name == UIPropertyName::TextWrap)
		{
			if (propertyValue == UIPropertyValue::None) _renderData._textWrap = EUITextWrap::None;
			else if (propertyValue == UIPropertyValue::Word) _renderData._textWrap = EUITextWrap::Word;
			else if (propertyValue == UIPropertyValue::Character) _renderData._textWrap = EUITextWrap::Character;
			else return false;
		}
else if (name == UIPropertyName::X)
			_layoutData._localRect._x = StrUtil::strToFloat<float>(value.c_str());
		else if (name == UIPropertyName::Y)
			_layoutData._localRect._y = StrUtil::strToFloat<float>(value.c_str());
		else if (name == UIPropertyName::Width)
		{
			_layoutData._flags |= EUILayoutFlags::HasWidth;
			_layoutData._localRect._width = StrUtil::strToFloat<float>(value.c_str());
			return _layoutData._localRect._width >= 0.0f;
		}
		else if (name == UIPropertyName::Height)
		{
			_layoutData._flags |= EUILayoutFlags::HasHeight;
			_layoutData._localRect._height = StrUtil::strToFloat<float>(value.c_str());
			return _layoutData._localRect._height >= 0.0f;
		}
		else if (name == UIPropertyName::BackgroundColor)
		{
			if (parseColor(value, _renderData._backgroundColor) == false)
				return false;
			_renderData._flags |= EUIRenderFlags::HasBackgroundColor;
			return true;
		}
		return true;
	}
}

namespace keyh
{
	void UIViewElementData::postDeserialize()
	{
		for (UITextStyleRun& style : _renderData._textStyles)
		{
			const bool validColor = parseColor(style._colorText, style._color);
			KEYH_ASSERT_DEV_ARGS(validColor, "UI element [%s] text style Color must be #RRGGBB or #RRGGBBAA.", _id.c_str());
			if (validColor == false)
				style._color = _renderData._textColor;
		}
		for (UIViewElementData* child : _children)
		{
			if (child == nullptr)
				continue;
			child->_parent = this;
			child->postDeserialize();
		}
	}

	void UIViewData::postDeserialize()
	{
		UIViewElementData* root = _root.get();
		if (root == nullptr)
			return;
		root->_parent = nullptr;
		root->postDeserialize();
	}

	bool UIViewData::updateLayout(float viewportWidth, float viewportHeight)
	{
		UIViewElementData* root = _root.get();
		if (root == nullptr)
		{
			KEYH_ASSERT_DEV(false, "UIViewData layout requires a successfully built root element.");
			return false;
		}
		if (viewportWidth < 0.0f || viewportHeight < 0.0f)
			return false;

		UILayoutRect viewport;
		viewport._width = viewportWidth;
		viewport._height = viewportHeight;
		return updateElementLayout(*root, viewport);
	}

	bool UIViewData::updateElementLayout(UIViewElementData& element, const UILayoutRect& viewport)
	{
		UILayoutData& layout = element._layoutData;
		UILayoutRect& rect = layout._resolvedRect;

		const bool isRoot = element._parent == nullptr;
		const UILayoutRect& parentRect = isRoot ? viewport : element._parent->_layoutData._resolvedRect;
		const UILayoutRect& local = layout._localRect;
		rect._x = parentRect._x + local._x;
		rect._y = parentRect._y + local._y;
		rect._width = isRoot && hasFlag(layout._flags, EUILayoutFlags::HasWidth) == false ? parentRect._width : local._width;
		rect._height = isRoot && hasFlag(layout._flags, EUILayoutFlags::HasHeight) == false ? parentRect._height : local._height;
		if (_finite(rect._x) == 0 || _finite(rect._y) == 0)
			return false;

		for (UIViewElementData* child : element._children)
		{
			if (child == nullptr)
				return false;
			if (updateElementLayout(*child, viewport) == false)
				return false;
		}
		return true;
	}
}
#include "generated/UIViewData.reflect_generated.cpp.inl"
