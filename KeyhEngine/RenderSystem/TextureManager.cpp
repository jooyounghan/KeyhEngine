#include "RenderSystemPch.h"
#include "TextureManager.h"
#include "RhiUploadManager.h"
#include "IRhiTexture.h"
#include "IRhiBindlessHandle.h"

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
	TextureManager::~TextureManager()
	{
	}

	void TextureManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
		if (_rhiDevice == nullptr || _uploadManager == nullptr || resource == nullptr || resource->_data.empty())
		{
			KEYH_ASSERT(false, "Texture loading requires a device, upload manager, and texture payload.");
			return;
		}

		resource->_texture = RhiAsyncBindlessTexture(
			_rhiDevice
			, _uploadManager
			, resource->_textureDesc
			, resource->_isCubeMap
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
