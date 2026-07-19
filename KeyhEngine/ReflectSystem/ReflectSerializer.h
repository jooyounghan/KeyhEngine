#pragma once
#include "IReflectObject.h"

namespace keyh
{
	struct ReflectSerializer
	{
		static void serializeToJson(const StringViewA& filePath, const IReflectObject* reflectObject);
		static void deserializeFromJson(const StringViewA& filePath, IReflectObject* reflectObject);
	};
}