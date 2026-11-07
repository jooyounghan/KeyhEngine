#pragma once

#include "IReflectObjectManager.h"

namespace keyh
{
	struct BinaryReflectDeserializer
	{
		template<typename ReflectObjectType>
		static bool deserialize(const utf8* filePath, ReflectObjectType* reflectObject);
	};

	struct JsonReflectDeserializer
	{
		template<typename ReflectObjectType>
		static bool deserialize(const utf8* filePath, ReflectObjectType* reflectObject);
	};

	template<typename Deserializer>
	class IReflectObjectLoader : public IReflectObjectManager
	{
	protected:
		IReflectObjectLoader(const Vector<StaticStringA>& reflectObjectDirectories);
		virtual ~IReflectObjectLoader() override = default;

	protected:
		template<typename ReflectObjectType>
		bool importReflectObjectFile(
			const StaticStringA& directoryPath
			, const utf8* fileName
			, const utf8* extension
		);

		template<typename ReflectObjectType>
		bool importReflectObjectFiles(const utf8* fileName, const utf8* extension);

		template<typename ReflectObjectType>
		bool importReflectObjectFiles(const utf8* extension);
	};

	using BinaryReflectObjectLoader = IReflectObjectLoader<BinaryReflectDeserializer>;
	using JsonReflectObjectLoader = IReflectObjectLoader<JsonReflectDeserializer>;
}

#include "IReflectObjectLoader.hpp"
