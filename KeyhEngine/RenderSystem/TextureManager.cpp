#include "RenderSystemPch.h"
#include "TextureManager.h"
#include "RhiUploadManager.h"

namespace keyh
{
	TextureManager::TextureManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const utf8* relativePath
		, const utf8* fileExtension
	)
		: RawResourceLoader<TextureData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
	{
	
	}
	void TextureManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
		resource->_rhiTexture = _rhiDevice->createTexture(resource->_textureDesc);
		_uploadManager->requestTextureUpload(
			resource->_rhiTexture.get()
			, resource->_data.data()
			, resource->_subresources
		);
	}

	void TextureManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
	}
}
