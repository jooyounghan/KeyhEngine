#pragma once
#include "UIMsdfData.h"
#include "UIMsdfTexture.h"

namespace keyh
{
	struct UIFontMetrics
	{
		uint32	_unitsPerEm = 0;
		float	_ascent = 0.0f;
		float	_descent = 0.0f;
		float	_lineGap = 0.0f;
	};

	class UIFontData
	{
	public:
		UIFontData() = default;
		REMOVE_COPY(UIFontData);
		REMOVE_MOVE(UIFontData);

	private:
		friend struct UIMsdfOutline;

		Vector<byte>	_fontBytes;
		UIFontMetrics	_metrics;
		UIMsdfAtlas		_atlas;
		UIMsdfTexture	_texture;

	private:
		struct CachedGlyphMetrics
		{
			uint16 _glyphIndex = 0;
			float _advance = 0.0f;
		};
		HashMap<uint32, CachedGlyphMetrics> _glyphMetrics;

	public:
		inline const UIFontMetrics& getMetrics() const { return _metrics; }
		inline const UIMsdfAtlas& getAtlas() const { return _atlas; }
		inline const UIMsdfTexture& getTexture() const { return _texture; }

	public:
		bool initialize(
			const uint32* codePoints
			, size_t count
			, IRhiDevice* device
			, RhiUploadManager* uploadManager
			, float pixelsPerEm
			, float distanceRange
			, uint32 atlasWidth
		);

		static Ptr<UIFontData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* extension
		);

	public:
		bool getGlyphMetrics(uint32 codePoint, uint16& glyphIndex, float& advance) const;

	private:
		bool calcGlyphIndex(uint32 codePoint, uint16& glyphIndex);
		bool calcGlyphAdvance(uint16 glyphIndex, float& advance);
		bool calcMsdfOutline(uint16 glyphIndex, UIMsdfOutline& outline);

	};
}
