#include "ReflectSystemPch.h"
#include "ReflectMetaObject.h"

namespace keyh
{
	const IReflectProperty* ReflectMetaObject::findProperty(const FlyweightStringA& propertyName) const
	{
		return findProperty(propertyName.getStringView());
	}

	const IReflectProperty* ReflectMetaObject::findProperty(const StringViewA& propertyName) const
	{
		using FindResult = HashMap<StringViewA, IReflectProperty*>::ConstFindResult;
		FindResult findResult = _propertyViewMap.find(propertyName);

		return findResult.isFound() ? *findResult.value() : nullptr;
	}
}
