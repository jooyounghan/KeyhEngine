#pragma once
#include "RhiAsyncUploadResource.h"

namespace keyh
{
	class TextureData
	{
		friend class TextureManager;

	public:
		TextureData() = default;
		~TextureData();

	public:
		REMOVE_COPY(TextureData);
		DEFAULT_MOVE(TextureData);

	public:
		static Ptr<TextureData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);

	private:
		Vector<byte>						_data;
		Vector<RhiTextureSubresourceData>	_subresources;
		bool								_isCubeMap = false;
		RhiTextureDesc						_textureDesc;

	private:
		RhiAsyncBindlessTexture	_texture;

	public:
		inline bool isReady() const { return _texture.isValid(); }

	public:
		uint32 getTextureIndex();
	};
}

