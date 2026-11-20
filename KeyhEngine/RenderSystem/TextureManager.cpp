#include "RenderSystemPch.h"
#include "TextureManager.h"
#include "RhiUploadManager.h"
#include "IRhiDevice.h"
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
		if (_uploadManager != nullptr)
			_uploadManager->waitForUploads();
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

		Ptr<IRhiTexture> texture = _rhiDevice->createTexture(resource->_textureDesc);
		if (texture == nullptr)
			return;

		resource->_texture = keyh::move(texture);
		resource->_textureBindlessHandle = _rhiDevice->createTextureBindlessHandle(
			resource->_texture.get()
			, resource->_isCubeMap
		);
		if (resource->_textureBindlessHandle == nullptr
			|| resource->_textureBindlessHandle->getBindlessDescriptorIndex() == kInvalidUint32)
		{
			resource->_textureBindlessHandle = nullptr;
			resource->_texture = nullptr;
			return;
		}
		
		resource->_uploadTicket = _uploadManager->requestTextureUpload(
			resource->_texture.get()
			, resource->_data.data()
			, resource->_subresources
		);
	}

	void TextureManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, TextureData* resource
	)
	{
		if (resource == nullptr)
			return;

		if (resource->_uploadTicket.isValid() && resource->_uploadTicket.isComplete() == false)
			_uploadManager->waitForUploads();

		resource->_textureBindlessHandle = nullptr;
		resource->_texture = nullptr;
	}
}
