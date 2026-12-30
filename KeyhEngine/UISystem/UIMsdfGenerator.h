#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	struct UIMsdfGenerator
	{
		// Colors a copy of the outline and generates an RGB8 distance field.
		static bool generateGlyph(
			const UIMsdfOutline& outline
			, uint32 unitsPerEm
			, float pixelsPerEm
			, float distanceRange
			, UIMsdfGlyphBitmap& bitmap
			, float cornerCosine = 0.5f
		);

		// Packs glyphs with matching pixels-per-em and distance range into an RGB8 atlas.
		// Atlas height is determined by the packed rows.
		static bool buildAtlas(
			const Vector<UIMsdfAtlasSource>& sources
			, uint32 atlasWidth
			, UIMsdfAtlas& atlas
		);
	};
}
