#pragma once
#include "ResourceLoader.h"
#include "IReflectObjectLoader.h"

namespace keyh
{
	template<typename T>
	class ReflectiveResourceLoader : public ResourceLoader<T>, public BinaryReflectObjectLoader
	{
	public:
		ReflectiveResourceLoader(
			const utf8* relativePath
			, const utf8* fileExtension
		);
		~ReflectiveResourceLoader() override = default;

	protected:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	private:
		void* loadResourceFromFile(const FlyweightStringA& resourceName) override;
	};
}
#include "ReflectiveResourceLoader.hpp"

