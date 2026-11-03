#pragma once

namespace keyh
{
    class REFLECTIVE(UIViewElementData)
    {
        KEYH_REFLECT_DECLARE_BODY(UIViewElementData)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Children")
		OwnerVector<UIViewElementData> _children;

    public:
		virtual ~UIViewElementData() = default;

    public:
        virtual void applyProperties(
            const FlyweightStringA & propertyName
            , const StaticStringA & propertyValue
        ) = 0;
    };

    class REFLECTIVE(UIViewData)
    {
        KEYH_REFLECT_DECLARE_BODY(UIViewData)

    REFLECT_PRIVATE:
        KEYH_REFLECT_PROPERTY(PropertyName = "Root")
        Ptr<UIViewElementData> _root;

    public:
		inline const UIViewElementData* getRoot() const { return _root.get(); }
    };
}
#include "generated/UIViewData.reflect_generated.inl"
