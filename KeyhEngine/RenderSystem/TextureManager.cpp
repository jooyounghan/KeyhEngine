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
		KEYH_ASSERT(_rhiDevice != nullptr, "TextureManager requires an RHI device at construction.");
		KEYH_ASSERT(_uploadManager != nullptr, "TextureManager requires an upload manager at construction.");
	}
	TextureManager::~TextureManager()
	{
	}

	void TextureManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
		if (resource == nullptr || resource->_data.empty())
		{
			KEYH_ASSERT(false, "Texture loading requires a non-null resource with texture payload.");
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
