#pragma once
#include "UIFontData.h"
#include "UIMsdfData.h"
#include "UIMsdfTexture.h"

namespace keyh
{
	class UIFontResource
	{
	public:
		UIFontResource() = default;
		REMOVE_COPY(UIFontResource);
		REMOVE_MOVE(UIFontResource);

	public:
		bool initialize(
			const UIFontData& font
			, const uint32* codePoints
			, size_t count
			, IRhiDevice* device
			, RhiUploadManager* uploadManager
			, float pixelsPerEm
			, float distanceRange
			, uint32 atlasWidth
		);

		inline const UIFontData& getFont() const { return *_font; }
		inline const UIMsdfAtlas& getAtlas() const { return _atlas; }
		inline const UIMsdfTexture& getTexture() const { return _texture; }

	private:
		const UIFontData* _font = nullptr;
		UIMsdfAtlas _atlas;
		UIMsdfTexture _texture;
	};
}