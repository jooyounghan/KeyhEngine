#pragma once
#include "IRhiTexture.h"

namespace keyh
{
	struct TextureSubresourceData
	{
		uint64 _offset = 0;
		uint64 _rowPitch = 0;
		uint64 _slicePitch = 0;
	};

	class TextureData
	{
	public:
		TextureData() = default;
		~TextureData() = default;

	public:
		TextureData(const TextureData&) = delete;
		TextureData& operator=(const TextureData&) = delete;

	public:
		TextureData(TextureData&& other) = default;
		TextureData& operator=(TextureData&& other) = default;

	public:
		static Ptr<TextureData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);

	private:
		Vector<byte>					_data;
		Vector<TextureSubresourceData>	_subresources;
		bool							_isCubeMap = false;
		RhiTextureDesc					_textureDesc;

	};
}

