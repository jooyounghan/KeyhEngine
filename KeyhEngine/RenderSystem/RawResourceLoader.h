#pragma once
#include "ResourceLoader.h"

namespace keyh
{
	template<typename T>
	class RawResourceLoader : public ResourceLoader<T>
	{
	public:
		RawResourceLoader(
			const utf8* relativePath
			, const utf8* fileExtension
		);
		~RawResourceLoader() override = default;

	private:
		void* loadResourceFromFile(const FlyweightStringA& resourceName) override;

		Vector<StaticStringA>	_rawResourceDirectories;
	};
}
#include "RawResourceLoader.hpp"

