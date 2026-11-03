#pragma once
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
	};

    class REFLECTIVE(UIViewDefinition)
    {
        KEYH_REFLECT_DECLARE_BODY(UIViewDefinition)

      REFLECT_PRIVATE:
        KEYH_REFLECT_PROPERTY(PropertyName = "Root")
        UIViewElementDefinition _root;
    };
}

