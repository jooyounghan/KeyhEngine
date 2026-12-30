#include "UISystemPch.h"
#include "UITextLayout.h"
#include "UIFontLoader.h"

namespace keyh
{
	bool UITextLayout::build(
		const UIFontData& font
		, const UIMsdfAtlas& atlas
		, const StaticStringA& text
		, const float2& origin
		, float fontSize
		, const float4& color
		, Vector<UIMsdfDrawArgument>& arguments
	)
	{
		const char* bytes = text.c_str();
		Vector<uint32> codePoints;
		for (size_t index = 0; index < text.length();)
		{
			const uint8 first = static_cast<uint8>(bytes[index++]);
			uint32 value = first;
			uint32 remaining = 0;
			uint32 minimum = 0;
			if (first < 0x80)
			{
				codePoints.push_back(value);
				continue;
			}
			if (first >= 0xC2 && first <= 0xDF) { value = first & 0x1F; remaining = 1; minimum = 0x80; }
			else if (first >= 0xE0 && first <= 0xEF) { value = first & 0x0F; remaining = 2; minimum = 0x800; }
			else if (first >= 0xF0 && first <= 0xF4) { value = first & 0x07; remaining = 3; minimum = 0x10000; }
			else return false;

			if (remaining > text.length() - index)
				return false;
			for (uint32 offset = 0; offset < remaining; ++offset)
			{
				const uint8 next = static_cast<uint8>(bytes[index++]);
				if ((next & 0xC0) != 0x80)
					return false;
				value = (value << 6) | (next & 0x3F);
			}
			if (value < minimum || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
				return false;
			codePoints.push_back(value);
		}
		return build(font, atlas, codePoints.data(), codePoints.size(), origin, fontSize, color, arguments);
	}
	bool UITextLayout::build(
		const UIFontData& font
		, const UIMsdfAtlas& atlas
		, const uint32* codePoints
		, size_t length
		, const float2& origin
		, float fontSize
		, const float4& color
		, Vector<UIMsdfDrawArgument>& arguments
	)
	{
		if ((codePoints == nullptr && length != 0) || font._metrics._unitsPerEm == 0
			|| !(fontSize > 0.0f && fontSize <= FLT_MAX)
			|| atlas._width == 0 || atlas._height == 0)
			return false;

		const float scale = fontSize / static_cast<float>(font._metrics._unitsPerEm);
		const float lineHeight = (font._metrics._ascent + font._metrics._descent + font._metrics._lineGap) * scale;
		if (!(lineHeight > 0.0f))
			return false;

		float penX = origin._x;
		float baseline = origin._y + font._metrics._ascent * scale;
		Vector<UIMsdfDrawArgument> result;
		for (size_t index = 0; index < length; ++index)
		{
			const uint32 codePoint = codePoints[index];
			if (codePoint == '\r')
				continue;
			if (codePoint == '\n')
			{
				penX = origin._x;
				baseline += lineHeight;
				continue;
			}

			uint16 glyphIndex = 0;
			float advance = 0.0f;
			if (UIFontLoader::getGlyphIndex(font, codePoint, glyphIndex) == false
				|| UIFontLoader::getGlyphAdvance(font, glyphIndex, advance) == false)
				return false;

			const UIMsdfGlyph* glyph = nullptr;
			for (size_t glyphOffset = 0; glyphOffset < atlas._glyphs.size(); ++glyphOffset)
			{
				if (atlas._glyphs[glyphOffset]._glyphIndex == glyphIndex)
				{
					glyph = &atlas._glyphs[glyphOffset];
					break;
				}
			}
			if (glyph == nullptr)
				return false;

			const UIGlyphAtlasRect& rect = glyph->_atlasRect;
			if (rect._x > atlas._width || rect._y > atlas._height
				|| rect._width > atlas._width - rect._x || rect._height > atlas._height - rect._y
				|| (rect._width == 0) != (rect._height == 0))
				return false;

			if (rect._width != 0)
			{
				// Glyph bounds are in em units, with positive Y pointing up.
				UIMsdfDrawArgument argument;
				argument._rect = float4(penX + glyph->_left * fontSize, baseline - glyph->_top * fontSize,
					(glyph->_right - glyph->_left) * fontSize, (glyph->_top - glyph->_bottom) * fontSize);
				argument._uvRect = float4(static_cast<float>(rect._x) / atlas._width, static_cast<float>(rect._y) / atlas._height,
					static_cast<float>(rect._width) / atlas._width, static_cast<float>(rect._height) / atlas._height);
				argument._color = color;
				result.push_back(argument);
			}
			penX += advance * scale;
		}
		arguments = keyh::move(result);
		return true;
	}
}
