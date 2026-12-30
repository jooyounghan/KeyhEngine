#pragma once
#include "UIFontData.h"

namespace keyh
{
	struct UIMsdfOutline;

	class UIFontLoader
	{
	public:
		static bool		loadFromFile(const utf8* filePath, UIFontData& fontData);

	public:
		static bool		getGlyphIndex(const UIFontData& fontData, uint32 codePoint, uint16& glyphIndex);
		static bool		getGlyphAdvance(const UIFontData& fontData, uint16 glyphIndex, float& advance);
		static bool		loadMsdfOutline(const UIFontData& fontData, uint16 glyphIndex, UIMsdfOutline& outline);
	};
}
