#include "ReflectSystemPch.h"
#include "ReflectMetaObject.h"

namespace keyh
{
	IReflectProperty* ReflectMetaObject::findProperty(const FlyweightStringA& propertyName)
	{
		HashMap<FlyweightStringA, IReflectProperty*>::FindResult findResult = _propertyMap.find(propertyName);
		if (findResult.isFound() == false)
			return nullptr;

		return *findResult.value();
	}
}
