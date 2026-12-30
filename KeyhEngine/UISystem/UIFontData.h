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

	struct UIGlyphData
	{
		uint32				_codePoint = 0;
		uint16				_glyphIndex = 0;
		float				_advance = 0.0f;
	};

	struct UIGlyphPoint
	{
		int32	_x = 0;
		int32	_y = 0;
		bool	_onCurve = false;
	};

	struct UIGlyphOutline
	{
		Vector<UIGlyphPoint>	_points;
		Vector<uint16>			_contourEnds;
	};

	struct UIFontData
	{
		Vector<byte>			_fontBytes;
		UIFontMetrics			_metrics;
		Vector<UIGlyphData>		_glyphs;
	};
}
