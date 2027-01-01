#pragma once

namespace keyh
{
	KEYH_REFLECT_ENUM
	enum class EUILayoutFlags : uint8
	{
		None = 0,
		HasWidth = 1 << 0,
		HasHeight = 1 << 1
	};

	KEYH_REFLECT_ENUM
	enum class EUIRenderFlags : uint8
	{
		None = 0,
		HasBackgroundColor = 1 << 0
	};

	KEYH_REFLECT_ENUM
	enum class EUITextHorizontalAlignment : uint8 
	{ 
		Left,
		Center, 
		Right 
	};

	KEYH_REFLECT_ENUM
	enum class EUITextVerticalAlignment : uint8 
	{ 
		Top, 
		Center, 
		Bottom 
	};
	
	KEYH_REFLECT_ENUM
	enum class EUITextWrap : uint8 
	{ 
		None, 
		Word, 
		Character 
	};

	struct REFLECTIVE(UITextStyleRun)
	{
		KEYH_REFLECT_DECLARE_BODY(UITextStyleRun)

		KEYH_REFLECT_PROPERTY(PropertyName = "Start")
		uint32 _start = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Length")
		uint32 _length = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Size")
		float _size = 0.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "Color")
		StaticStringA _colorText = StaticStringA("#FFFFFFFF");
		sRGB _color = sRGB(255, 255, 255, 255);
		KEYH_REFLECT_PROPERTY(PropertyName = "Bold")
		bool _bold = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "Italic")
		bool _italic = false;
	};

	struct REFLECTIVE(UILayoutRect)
	{
		KEYH_REFLECT_DECLARE_BODY(UILayoutRect)

		KEYH_REFLECT_PROPERTY(PropertyName = "X")
		float _x = 0.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "Y")
		float _y = 0.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "Width")
		float _width = 0.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "Height")
		float _height = 0.0f;
	};

	struct REFLECTIVE(UILayoutData)
	{
		KEYH_REFLECT_DECLARE_BODY(UILayoutData)

		KEYH_REFLECT_PROPERTY(PropertyName = "LocalRect")
		UILayoutRect _localRect;
		KEYH_REFLECT_PROPERTY(PropertyName = "Flags")
		EUILayoutFlags _flags = EUILayoutFlags::None;

		// Calculated for the current viewport after loading.
		UILayoutRect _resolvedRect;
	};

	struct REFLECTIVE(UIRenderData)
	{
		KEYH_REFLECT_DECLARE_BODY(UIRenderData)

		KEYH_REFLECT_PROPERTY(PropertyName = "BackgroundColor")
		sRGB _backgroundColor;
		KEYH_REFLECT_PROPERTY(PropertyName = "Flags")
		EUIRenderFlags _flags = EUIRenderFlags::None;
		KEYH_REFLECT_PROPERTY(PropertyName = "Font")
		FlyweightStringA _font = FlyweightStringA("Default");
		KEYH_REFLECT_PROPERTY(PropertyName = "TextSize")
		float _textSize = 16.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "TextColor")
		sRGB _textColor = sRGB(255, 255, 255, 255);
		KEYH_REFLECT_PROPERTY(PropertyName = "TextHorizontalAlignment")
		EUITextHorizontalAlignment _horizontalAlignment = EUITextHorizontalAlignment::Left;
		KEYH_REFLECT_PROPERTY(PropertyName = "TextVerticalAlignment")
		EUITextVerticalAlignment _verticalAlignment = EUITextVerticalAlignment::Top;
		KEYH_REFLECT_PROPERTY(PropertyName = "TextWrap")
		EUITextWrap _textWrap = EUITextWrap::Word;
		KEYH_REFLECT_PROPERTY(PropertyName = "TextStyles")
		Vector<UITextStyleRun> _textStyles;
	};

	class REFLECTIVE(UIViewElementData)
	{
		KEYH_REFLECT_DECLARE_BODY(UIViewElementData)

		friend class UIViewData;
		friend struct UIViewElementDataBuilder;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Children")
		OwnerVector<UIViewElementData> _children;
		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		FlyweightStringA _type;
		KEYH_REFLECT_PROPERTY(PropertyName = "Id")
		FlyweightStringA _id;
		KEYH_REFLECT_PROPERTY(PropertyName = "Text")
		StaticStringA _text;
		KEYH_REFLECT_PROPERTY(PropertyName = "Layout")
		UILayoutData _layoutData;
		KEYH_REFLECT_PROPERTY(PropertyName = "Render")
		UIRenderData _renderData;

	private:
		const UIViewElementData* _parent = nullptr;

	public:
		virtual ~UIViewElementData() = default;
		virtual bool applyProperty(const FlyweightStringA& name, const StaticStringA& value);
		void postDeserialize() override;

	public:
		inline const FlyweightStringA&					getType() const { return _type; }
		inline const FlyweightStringA&					getId() const { return _id; }
		inline const StaticStringA&						getText() const { return _text; }
		inline const UILayoutData&						getLayoutData() const { return _layoutData; }
		inline const UIRenderData&						getRenderData() const { return _renderData; }
		inline const OwnerVector<UIViewElementData>&	getChildren() const { return _children; }
		inline void										setType(const FlyweightStringA& type) { _type = type; }
	};

	class REFLECTIVE(UIViewData)
	{
		KEYH_REFLECT_DECLARE_BODY(UIViewData)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Root")
		Ptr<UIViewElementData> _root;

	public:
		UIViewData(UIViewData&& other) = default;

	public:
		void postDeserialize() override;
		bool updateLayout(float viewportWidth, float viewportHeight);

		inline const UIViewElementData* getRoot() const { return _root.get(); }

	private:
		static bool updateElementLayout(UIViewElementData& element, const UILayoutRect& viewport);
	};
}

#include "generated/UIViewData.reflect_generated.inl"
