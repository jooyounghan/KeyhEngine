#pragma once

namespace keyh
{
	template<typename T> class ResourceHandle;

	class REFLECTIVE(TextureData)
	{
		friend class TextureManager;

		KEYH_REFLECT_DECLARE_BODY(TextureData)

	public:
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

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "TextureName")
		FlyweightStringA _textureName;

	private:
		// Reflected instances retain a manager-owned DDS resource; payloads remain shared.
		Ptr<ResourceHandle<TextureData>> _textureResource;

	private:
		Vector<byte>						_data;
		Vector<RhiTextureSubresourceData>	_subresources;
		bool								_isCubeMap = false;
		RhiTextureDesc						_textureDesc;

	private:
		RhiAsyncBindlessTexture	_texture;

	public:
		bool isReady() const;
		inline const FlyweightStringA& getTextureName() const { return _textureName; }

	public:
		uint32 getTextureIndex() const;
	};
}


#include "generated/TextureData.reflect_generated.inl"
