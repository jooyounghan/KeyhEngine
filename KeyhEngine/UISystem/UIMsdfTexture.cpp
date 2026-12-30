#include "UISystemPch.h"
#include "UIMsdfTexture.h"
#include "UIMsdfData.h"

namespace keyh
{
	bool UIMsdfTexture::initialize(
		IRhiDevice* device
		, RhiUploadManager* uploadManager
		, const UIMsdfAtlas& atlas
	)
	{
		if (_texture.getResource() != nullptr || device == nullptr || uploadManager == nullptr
			|| atlas._width == 0 || atlas._height == 0 || !(atlas._distanceRange > 0.0f))
			return false;

		const uint64 pixelCount = static_cast<uint64>(atlas._width) * atlas._height;
		if (pixelCount > kInvalidUint32 / 4 || atlas._pixels.size() != pixelCount * 3)
			return false;

		Vector<byte> pixels;
		pixels.resize(static_cast<size_t>(pixelCount * 4));
		for (size_t index = 0; index < pixelCount; ++index)
		{
			pixels[index * 4] = atlas._pixels[index * 3];
			pixels[index * 4 + 1] = atlas._pixels[index * 3 + 1];
			pixels[index * 4 + 2] = atlas._pixels[index * 3 + 2];
			pixels[index * 4 + 3] = 255;
		}

		RhiTextureDesc desc;
		desc._width = atlas._width;
		desc._height = atlas._height;
		desc._format = EResourceFormat::R8G8B8A8_UNorm;

		RhiTextureSubresourceData subresource;
		subresource._rowPitch = static_cast<uint64>(atlas._width) * 4;
		subresource._slicePitch = pixelCount * 4;
		subresource._sizeInBytes = pixelCount * 4;
		Vector<RhiTextureSubresourceData> subresources;
		subresources.push_back(subresource);
		_texture = RhiAsyncBindlessTexture(device, uploadManager, desc, false, pixels.data(), subresources);
		if (_texture.getResource() == nullptr)
			return false;
		_distanceRange = atlas._distanceRange;
		return true;
	}

	bool UIMsdfTexture::isReady() const
	{
		return _texture.isValid();
	}

	uint32 UIMsdfTexture::getTextureIndex() const
	{
		return isReady() ? _texture.getResourceView()->getBindlessDescriptorIndex() : kInvalidUint32;
	}
}
