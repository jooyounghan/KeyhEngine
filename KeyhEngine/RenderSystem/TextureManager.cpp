#include "RenderSystemPch.h"
#include "TextureManager.h"

namespace keyh
{
	TextureManager::TextureManager(
		IRhiDevice* rhiDevice
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: RawResourceLoader<TextureData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
	{
	
	}
	void TextureManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{}

	void TextureManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{}
}
