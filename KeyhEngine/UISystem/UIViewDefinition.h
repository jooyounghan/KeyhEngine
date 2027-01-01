#pragma once
#include "UIViewData.h"
namespace keyh
{
	using UIPropertyMap = HashMap<FlyweightStringA, StaticStringA>;
	class REFLECTIVE(UIViewElementDefinition)
	{
		KEYH_REFLECT_DECLARE_BODY(UIViewElementDefinition)
	
    REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		FlyweightStringA _type;
		KEYH_REFLECT_PROPERTY(PropertyName = "Properties")
		UIPropertyMap _properties;
		KEYH_REFLECT_PROPERTY(PropertyName = "Children")
		Vector<UIViewElementDefinition> _children;
		KEYH_REFLECT_PROPERTY(PropertyName = "TextStyles")
		Vector<UITextStyleRun> _textStyles;

	public:
		inline const FlyweightStringA&				getType() const { return _type; }
		inline const UIPropertyMap&					getProperties() const { return _properties; }
		inline const Vector<UIViewElementDefinition>&	getChildren() const { return _children; }
		inline const Vector<UITextStyleRun>& getTextStyles() const { return _textStyles; }
    };

    class REFLECTIVE(UIViewDefinition)
    {
        KEYH_REFLECT_DECLARE_BODY(UIViewDefinition)

      REFLECT_PRIVATE:
        KEYH_REFLECT_PROPERTY(PropertyName = "Root")
		UIViewElementDefinition _root;

	public:
		inline const UIViewElementDefinition& getRoot() const { return _root; }
    };
}

#include "generated/UIViewDefinition.reflect_generated.inl"
