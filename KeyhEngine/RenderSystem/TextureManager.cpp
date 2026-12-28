#include "RenderSystemPch.h"
#include "TextureManager.h"
#include "TextureData.h"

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

	bool TextureManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
		return true;
	}

	bool TextureManager::prepareTexture(TextureData* texture)
	{
		if (texture == nullptr || texture->_textureName == FlyweightStringA::Empty)
			return false;
		if (texture->_data.empty() == false || texture->_textureResource != nullptr)
			return true;

		Ptr<ResourceHandle<TextureData>> handle = makePtr<ResourceHandle<TextureData>>(requestResource(texture->_textureName));
		if (handle->isValid() == false)
			return false;
		texture->_textureResource = keyh::move(handle);
		return true;
	}

	bool TextureManager::initializeTextureGpuData(TextureData* texture)
	{
		if (texture == nullptr)
			return false;

		TextureData* resource = texture->_textureResource != nullptr ? texture->_textureResource->get() : texture;
		if (resource->_data.empty())
			return false;
		if (resource->_texture.getResource() != nullptr)
			return true;

		resource->_texture = RhiAsyncBindlessTexture(
			_rhiDevice, _uploadManager, resource->_textureDesc, resource->_isCubeMap
			, resource->_data.data(), resource->_subresources
		);
		return resource->_texture.getResource() != nullptr;
	}

	void TextureManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
	}
}
