#pragma once

namespace keyh
{
	struct UIFontMetrics
	{
		uint32	_unitsPerEm = 0;
		float	_ascent = 0.0f;
		float	_descent = 0.0f;
		float	_lineGap = 0.0f;
	};

	struct UIGlyphAtlasRect
	{
		uint32 _x = 0;
		uint32 _y = 0;
		uint32 _width = 0;
		uint32 _height = 0;
	};

	struct UIGlyphData
	{
		uint32				_codePoint = 0;
		float				_advance = 0.0f;

		float				_bearingX = 0.0f;
		float				_bearingY = 0.0f;
		float				_width = 0.0f;
		float				_height = 0.0f;

		UIGlyphAtlasRect	_atlasRect;
	};

	struct UIFontData
	{
		Vector<byte>			_fontBytes;
		UIFontMetrics			_metrics;
		Vector<UIGlyphData>		_glyphs;
		uint32					_atlasWidth = 0;
		uint32					_atlasHeight = 0;
	};
}
