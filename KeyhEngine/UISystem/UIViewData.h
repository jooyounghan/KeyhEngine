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
		inline const FlyweightStringA&                          getType() const { return _type; }
		inline const HashMap<FlyweightStringA, StaticStringA>&  getProperties() const { return _properties; }
		inline const OwnerVector<UIViewElementData>&            getChildren() const { return _children; }
		inline void                                             setType(const FlyweightStringA& type) { _type = type; }

    public:
        virtual void applyProperties(
            const FlyweightStringA & propertyName
            , const StaticStringA & propertyValue
        )
        {
            _properties.insert(propertyName, propertyValue);
        }

    private:
        FlyweightStringA                            _type;
        HashMap<FlyweightStringA, StaticStringA>    _properties;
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
