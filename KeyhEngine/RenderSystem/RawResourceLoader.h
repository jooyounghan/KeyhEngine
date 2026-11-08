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

	protected:
		virtual void* loadResource(const FlyweightStringA& resourceName) override;

	private:
		Vector<StaticStringA>	_rawResourceDirectories;
	};
}
#include "RawResourceLoader.hpp"

