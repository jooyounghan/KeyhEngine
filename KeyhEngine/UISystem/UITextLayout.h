#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	struct UIFontData;

	class UITextLayout
	{
	public:
		// UTF-8 text is decoded to Unicode code points before layout.
		static bool build(
			const UIFontData& font
			, const UIMsdfAtlas& atlas
			, const StaticStringA& text
			, const float2& origin
			, float fontSize
			, const float4& color
			, Vector<UIMsdfDrawArgument>& arguments
		);
	public:
		// Input is an array of Unicode code points. Origin is the top-left of the first line.
		// Missing glyphs fail the layout. Coordinates and font size are in screen pixels.
		static bool build(
			const UIFontData& font
			, const UIMsdfAtlas& atlas
			, const uint32* codePoints
			, size_t length
			, const float2& origin
			, float fontSize
			, const float4& color
			, Vector<UIMsdfDrawArgument>& arguments
		);
	};
}
