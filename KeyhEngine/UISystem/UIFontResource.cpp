#include "UISystemPch.h"
#include "UIFontResource.h"
#include "UIFontLoader.h"
#include "UIMsdfGenerator.h"

namespace keyh
{
	bool UIFontResource::initialize(
		const UIFontData& font
		, const uint32* codePoints
		, size_t count
		, IRhiDevice* device
		, RhiUploadManager* uploadManager
		, float pixelsPerEm
		, float distanceRange
		, uint32 atlasWidth
	)
	{
		if (_atlas._width != 0 || codePoints == nullptr || count == 0
			|| device == nullptr || uploadManager == nullptr)
			return false;

		Vector<UIMsdfAtlasSource> sources;
		HashSet<uint16> indices;
		for (size_t index = 0; index < count; ++index)
		{
			uint16 glyphIndex = 0;
			if (UIFontLoader::getGlyphIndex(font, codePoints[index], glyphIndex) == false)
				return false;
			if (indices.find(glyphIndex).isFound())
				continue;
			indices.insert(glyphIndex);

			UIMsdfAtlasSource source;
			source._glyphIndex = glyphIndex;
			UIMsdfOutline outline;
			if (UIFontLoader::loadMsdfOutline(font, glyphIndex, outline) == false
				|| UIMsdfGenerator::generateGlyph(outline, font._metrics._unitsPerEm, pixelsPerEm, distanceRange, source._bitmap) == false)
				return false;
			sources.push_back(keyh::move(source));
		}

		UIMsdfAtlas atlas;
		if (UIMsdfGenerator::buildAtlas(sources, atlasWidth, atlas) == false
			|| _texture.initialize(device, uploadManager, atlas) == false)
			return false;

		_font = &font;
		_atlas = keyh::move(atlas);
		return true;
	}
}