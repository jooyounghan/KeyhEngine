#pragma once

namespace keyh
{
	struct UIGlyphAtlasRect
	{
		uint32 _x = 0;
		uint32 _y = 0;
		uint32 _width = 0;
		uint32 _height = 0;
	};

	enum class EUIMsdfEdgeType : uint8
	{
		Line,
		Quadratic
	};

	enum class EUIMsdfEdgeColor : uint8
	{
		Yellow = 3,
		Magenta = 5,
		Cyan = 6,
		White = 7
	};

	struct UIMsdfEdge
	{
		float2				_start;
		float2				_control;
		float2				_end;
		EUIMsdfEdgeType		_type = EUIMsdfEdgeType::Line;
		EUIMsdfEdgeColor	_color = EUIMsdfEdgeColor::White;
	};

	struct UIMsdfOutline
	{
		Vector<UIMsdfEdge>	_edges;
		Vector<uint32>		_contourEnds;

	};

	struct UIMsdfGlyphBitmap
	{
		uint16			_glyphIndex = 0;
		float			_pixelsPerEm = 0.0f;
		float			_distanceRange = 0.0f;
		uint32			_width = 0;
		uint32			_height = 0;
		float			_left = 0.0f;
		float			_bottom = 0.0f;
		float			_right = 0.0f;
		float			_top = 0.0f;
		Vector<byte>	_pixels;

		bool generateGlyph(
			const UIMsdfOutline& outline
			, uint16 glyphIndex
			, uint32 unitsPerEm
			, float pixelsPerEm
			, float distanceRange
			, float cornerCosine = 0.5f
		);
	};

	struct UIMsdfGlyph
	{
		uint16				_glyphIndex = 0;
		UIGlyphAtlasRect	_atlasRect;
		float				_left = 0.0f;
		float				_bottom = 0.0f;
		float				_right = 0.0f;
		float				_top = 0.0f;
	};

	struct UIMsdfAtlas
	{
		uint32				_width = 0;
		uint32				_height = 0;
		float				_pixelsPerEm = 0.0f;
		float				_distanceRange = 0.0f;
		Vector<UIMsdfGlyph>	_glyphs;

		Vector<byte>		_pixels;

		bool buildAtlas(const Vector<UIMsdfGlyphBitmap>& glyphBitmaps, uint32 atlasWidth);
	};
}
