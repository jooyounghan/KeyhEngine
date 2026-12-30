#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	struct UIMsdfGenerator
	{
		// A turn of at least acos(cornerCosine) is treated as a corner.
		static bool colorEdges(float cornerCosine, UIMsdfOutline& outline);

		// Positive distances are on the right side of clockwise TrueType contours.
		// The sample point and returned distances use font design units.
		static bool evaluateDistance(
			const UIMsdfOutline& outline
			, const float2& point
			, float3& distance
		);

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
