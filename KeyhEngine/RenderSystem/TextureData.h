#pragma once
#include "RhiUploadTicket.h"

namespace keyh
{
	class IRhiTexture;
	class IRhiBindlessHandle;

	class TextureData
	{
		friend class TextureManager;

	public:
		TextureData() = default;
		~TextureData();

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
		Vector<byte>						_data;
		Vector<RhiTextureSubresourceData>	_subresources;
		bool								_isCubeMap = false;
		RhiTextureDesc						_textureDesc;

	private:
		Ptr<IRhiTexture>				_texture;
		Ptr<IRhiBindlessHandle>			_textureBindlessHandle;
		RhiUploadTicket					_uploadTicket;

	public:
		inline bool isReady() const { return _uploadTicket.isComplete(); }

	public:
		uint32 getTextureIndex();
	};
}

