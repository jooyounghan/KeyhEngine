#include "UISystemPch.h"
#include "UIFontData.h"

namespace keyh
{
	struct UIFontTable
	{
		size_t _offset = 0;
		size_t _length = 0;
	};

	static uint16 readFontUint16(const byte* data)
	{
		return static_cast<uint16>((static_cast<uint16>(data[0]) << 8) | data[1]);
	}

	static int16 readFontInt16(const byte* data)
	{
		const uint16 value = readFontUint16(data);
		return value < 0x8000 ? static_cast<int16>(value) : static_cast<int16>(static_cast<int32>(value) - 0x10000);
	}

	static uint32 readFontUint32(const byte* data)
	{
		return (static_cast<uint32>(data[0]) << 24)
			| (static_cast<uint32>(data[1]) << 16)
			| (static_cast<uint32>(data[2]) << 8)
			| static_cast<uint32>(data[3]);
	}

	static bool findFontTable(const byte* data, size_t size, uint16 tableCount, uint32 tag, UIFontTable& table)
	{
		for (uint16 index = 0; index < tableCount; ++index)
		{
			const byte* record = data + 12 + static_cast<size_t>(index) * 16;
			if (readFontUint32(record) != tag)
				continue;

			const uint32 offset = readFontUint32(record + 8);
			const uint32 length = readFontUint32(record + 12);
			if (offset > size || length > size - offset)
				return false;

			table._offset = offset;
			table._length = length;
			return true;
		}
		return false;
	}

	bool UIFontData::initialize(
		const uint32* codePoints
		, size_t count
		, IRhiDevice* device
		, RhiUploadManager* uploadManager
		, float pixelsPerEm
		, float distanceRange
		, uint32 atlasWidth
	)
	{
		if (_atlas._width != 0 || codePoints == nullptr || count == 0 || device == nullptr || uploadManager == nullptr)
			return false;

		Vector<UIMsdfGlyphBitmap> glyphBitmaps;
		HashSet<uint16> indices;
		HashMap<uint32, CachedGlyphMetrics> glyphMetrics;
		for (size_t index = 0; index < count; ++index)
		{
			uint32 codePoint = codePoints[index];
			if (glyphMetrics.find(codePoint).isFound())
				continue;

			uint16 glyphIndex = 0;
			if (calcGlyphIndex(codePoint, glyphIndex) == false)
				return false;
			float advance = 0.0f;
			if (calcGlyphAdvance(glyphIndex, advance) == false)
				return false;

			CachedGlyphMetrics metrics;
			metrics._glyphIndex = glyphIndex;
			metrics._advance = advance;
			glyphMetrics.insert(codePoint, metrics);

			if (indices.find(glyphIndex).isFound())
				continue;
			indices.insert(glyphIndex);

			UIMsdfOutline outline;
			if (calcMsdfOutline(glyphIndex, outline) == false)
				return false;

			UIMsdfGlyphBitmap bitmap;
			if (bitmap.generateGlyph(outline, glyphIndex, _metrics._unitsPerEm, pixelsPerEm, distanceRange) == false)
				return false;

			glyphBitmaps.push_back(keyh::move(bitmap));
		}

		UIMsdfAtlas atlas;
		if (atlas.buildAtlas(glyphBitmaps, atlasWidth) == false
			|| _texture.initialize(device, uploadManager, atlas) == false)
			return false;

		_atlas = keyh::move(atlas);
		_glyphMetrics = keyh::move(glyphMetrics);
		return true;
	}

	Ptr<UIFontData> UIFontData::loadFromFile(
		const StaticStringA& directory
		, const utf8* fileName
		, const utf8* extension
	)
	{
		if (fileName == nullptr || extension == nullptr)
			return nullptr;

		StaticBufferA<kMaxPathLength> expandedPath;
		const DWORD length = ::ExpandEnvironmentStringsA(fileName, expandedPath.getBuffer(), kMaxPathLength);
		if (length == 0 || length > kMaxPathLength)
			return nullptr;

		const char* name = expandedPath.getBuffer();
		StaticBufferA<kMaxPathLength> path;
		if ((name[0] != 0 && name[1] == ':') || name[0] == '/' || name[0] == '\\')
			path.format("%s%s", name, extension);
		else
			path.format("%s\\%s%s", directory.c_str(), name, extension);

		Ptr<UIFontData> font = makePtr<UIFontData>();
		File file;
		if (file.load(path.getBuffer()) == false)
			return nullptr;

		const byte* data = reinterpret_cast<const byte*>(file.getStringBuffer());
		const size_t size = file.getFileSize();
		if (data == nullptr || size < 12 || size > kInvalidUint32)
			return nullptr;

		// TrueType outlines in an sfnt container, version 1.0.
		if (readFontUint32(data) != 0x00010000)
			return nullptr;

		const uint16 tableCount = readFontUint16(data + 4);
		if (tableCount == 0 || static_cast<size_t>(tableCount) > (size - 12) / 16)
			return nullptr;

		UIFontTable head;
		UIFontTable hhea;
		UIFontTable maxp;
		UIFontTable hmtx;
		UIFontTable cmap;
		UIFontTable glyf;
		UIFontTable loca;
		if (findFontTable(data, size, tableCount, 0x68656164, head) == false || head._length < 54
			|| findFontTable(data, size, tableCount, 0x68686561, hhea) == false || hhea._length < 36
			|| findFontTable(data, size, tableCount, 0x6D617870, maxp) == false || maxp._length < 6
			|| findFontTable(data, size, tableCount, 0x686D7478, hmtx) == false
			|| findFontTable(data, size, tableCount, 0x636D6170, cmap) == false || cmap._length < 4
			|| findFontTable(data, size, tableCount, 0x676C7966, glyf) == false
			|| findFontTable(data, size, tableCount, 0x6C6F6361, loca) == false)
			return nullptr;

		const uint16 unitsPerEm = readFontUint16(data + head._offset + 18);
		const uint16 glyphCount = readFontUint16(data + maxp._offset + 4);
		const uint16 metricCount = readFontUint16(data + hhea._offset + 34);
		const int16 locaFormat = readFontInt16(data + head._offset + 50);
		if (unitsPerEm < 16 || unitsPerEm > 16384 || glyphCount == 0 || metricCount == 0
			|| metricCount > glyphCount || (locaFormat != 0 && locaFormat != 1))
			return nullptr;

		const size_t requiredMetrics = static_cast<size_t>(metricCount) * 4 + static_cast<size_t>(glyphCount - metricCount) * 2;
		const size_t requiredLoca = (static_cast<size_t>(glyphCount) + 1) * (locaFormat == 0 ? 2 : 4);
		if (hmtx._length < requiredMetrics || loca._length < requiredLoca)
			return nullptr;

		font->_metrics._unitsPerEm = unitsPerEm;
		font->_metrics._ascent = static_cast<float>(readFontInt16(data + hhea._offset + 4));
		font->_metrics._descent = -static_cast<float>(readFontInt16(data + hhea._offset + 6));
		font->_metrics._lineGap = static_cast<float>(readFontInt16(data + hhea._offset + 8));
		font->_fontBytes.resize(size);
		memcpy(font->_fontBytes.data(), data, size);
		return font;
	}

	static bool lookupCmapFormat4(const byte* data, size_t size, uint32 codePoint, uint16& glyphIndex)
	{
		if (size < 16 || codePoint > 0xFFFF)
			return false;

		const uint16 length = readFontUint16(data + 2);
		const uint16 segmentCountX2 = readFontUint16(data + 6);
		if (length > size || length < 16 || segmentCountX2 == 0 || (segmentCountX2 & 1) != 0)
			return false;

		const size_t segmentCount = segmentCountX2 / 2;
		if (segmentCount > (length - 16) / 8)
			return false;

		const size_t startOffset = 16 + segmentCount * 2;
		const size_t deltaOffset = startOffset + segmentCount * 2;
		const size_t rangeOffset = deltaOffset + segmentCount * 2;
		const size_t glyphArrayOffset = rangeOffset + segmentCount * 2;
		for (size_t index = 0; index < segmentCount; ++index)
		{
			const uint16 end = readFontUint16(data + 14 + index * 2);
			const uint16 start = readFontUint16(data + startOffset + index * 2);
			if (start > end)
				return false;

			if (codePoint < start || codePoint > end)
				continue;

			const uint16 delta = readFontUint16(data + deltaOffset + index * 2);
			const size_t rangeWord = rangeOffset + index * 2;
			const uint16 range = readFontUint16(data + rangeWord);
			if (range == 0)
				glyphIndex = static_cast<uint16>(codePoint + delta);
			else
			{
				const size_t glyphOffset = rangeWord + range + static_cast<size_t>(codePoint - start) * 2;
				if ((range & 1) != 0 || glyphOffset < glyphArrayOffset || glyphOffset > length - 2)
					return false;
				const uint16 glyph = readFontUint16(data + glyphOffset);
				glyphIndex = glyph == 0 ? 0 : static_cast<uint16>(glyph + delta);
			}

			return true;
		}
		return false;
	}

	static bool lookupCmapFormat12(const byte* data, size_t size, uint32 codePoint, uint16& glyphIndex)
	{
		if (size < 16)
			return false;

		const uint32 length = readFontUint32(data + 4);
		const uint32 groupCount = readFontUint32(data + 12);
		if (length > size || length < 16 || groupCount > (length - 16) / 12)
			return false;

		for (uint32 index = 0; index < groupCount; ++index)
		{
			const byte* group = data + 16 + static_cast<size_t>(index) * 12;
			const uint32 start = readFontUint32(group);
			const uint32 end = readFontUint32(group + 4);
			const uint32 firstGlyph = readFontUint32(group + 8);
			if (start > end || end > 0x10FFFF)
				return false;

			if (codePoint < start || codePoint > end)
				continue;

			const uint32 offset = codePoint - start;
			if (firstGlyph > 0xFFFF || offset > 0xFFFF - firstGlyph)
				return false;

			glyphIndex = static_cast<uint16>(firstGlyph + offset);
			return true;
		}
		return false;
	}

	bool UIFontData::getGlyphMetrics(uint32 codePoint, uint16& glyphIndex, float& advance) const
	{
		HashMap<uint32, CachedGlyphMetrics>::ConstFindResult result = _glyphMetrics.find(codePoint);
		if (result.isFound() == false)
			return false;
		glyphIndex = result.value()->_glyphIndex;
		advance = result.value()->_advance;
		return true;
	}

	bool UIFontData::calcGlyphIndex(uint32 codePoint, uint16& glyphIndex)
	{
		glyphIndex = 0;
		if (codePoint > 0x10FFFF || (codePoint >= 0xD800 && codePoint <= 0xDFFF))
			return false;

		const size_t size = _fontBytes.size();
		if (size < 12)
			return false;

		const byte* data = _fontBytes.data();
		if (readFontUint32(data) != 0x00010000)
			return false;

		const uint16 tableCount = readFontUint16(data + 4);
		if (tableCount == 0 || tableCount > (size - 12) / 16)
			return false;

		UIFontTable cmap;
		UIFontTable maxp;
		if (findFontTable(data, size, tableCount, 0x636D6170, cmap) == false || cmap._length < 4
			|| findFontTable(data, size, tableCount, 0x6D617870, maxp) == false || maxp._length < 6)
			return false;

		const uint16 glyphCount = readFontUint16(data + maxp._offset + 4);
		const byte* cmapData = data + cmap._offset;
		const uint16 recordCount = readFontUint16(cmapData + 2);
		if (readFontUint16(cmapData) != 0 || recordCount > (cmap._length - 4) / 8)
			return false;

		size_t selectedOffset = 0;
		uint16 selectedFormat = 0;
		for (uint16 index = 0; index < recordCount; ++index)
		{
			const byte* record = cmapData + 4 + static_cast<size_t>(index) * 8;
			const uint16 platform = readFontUint16(record);
			const uint16 encoding = readFontUint16(record + 2);
			if (platform != 0 && !(platform == 3 && (encoding == 1 || encoding == 10)))
				continue;

			const uint32 offset = readFontUint32(record + 4);
			if (offset > cmap._length || cmap._length - offset < 2)
				return false;

			const uint16 format = readFontUint16(cmapData + offset);
			if ((format == 12 && selectedFormat != 12) || (format == 4 && selectedFormat == 0))
			{
				selectedOffset = offset;
				selectedFormat = format;
			}
		}

		if (selectedFormat == 0)
			return false;

		uint16 result = 0;
		const byte* subtable = cmapData + selectedOffset;
		const size_t subtableSize = cmap._length - selectedOffset;
		const bool found = selectedFormat == 12
			? lookupCmapFormat12(subtable, subtableSize, codePoint, result)
			: lookupCmapFormat4(subtable, subtableSize, codePoint, result);

		if (found == false || result == 0 || result >= glyphCount)
			return false;

		glyphIndex = result;
		return true;
	}

	bool UIFontData::calcGlyphAdvance(uint16 glyphIndex, float& advance)
	{
		advance = 0.0f;
		const byte* data = _fontBytes.data();
		const size_t size = _fontBytes.size();
		if (data == nullptr || size < 12)
			return false;

		const uint16 tableCount = readFontUint16(data + 4);
		if (static_cast<size_t>(tableCount) > (size - 12) / 16)
			return false;

		UIFontTable hhea;
		UIFontTable maxp;
		UIFontTable hmtx;
		if (findFontTable(data, size, tableCount, 0x68686561, hhea) == false || hhea._length < 36
			|| findFontTable(data, size, tableCount, 0x6D617870, maxp) == false || maxp._length < 6
			|| findFontTable(data, size, tableCount, 0x686D7478, hmtx) == false)
			return false;

		const uint16 glyphCount = readFontUint16(data + maxp._offset + 4);
		const uint16 metricCount = readFontUint16(data + hhea._offset + 34);
		if (glyphIndex >= glyphCount || metricCount == 0 || metricCount > glyphCount
			|| hmtx._length < static_cast<size_t>(metricCount) * 4 + static_cast<size_t>(glyphCount - metricCount) * 2)
			return false;

		// Glyphs after the last long horizontal metric reuse its advance width.
		const uint16 metricIndex = glyphIndex < metricCount ? glyphIndex : static_cast<uint16>(metricCount - 1);
		advance = static_cast<float>(readFontUint16(data + hmtx._offset + static_cast<size_t>(metricIndex) * 4));
		return true;
	}


}


namespace keyh
{

	struct UIGlyphPoint
	{
		int32 _x = 0;
		int32 _y = 0;
		bool _onCurve = false;
	};




static bool readGlyphCoordinate(const byte* data, size_t size, size_t& offset, byte flag, byte shortMask, byte sameMask, int32& coordinate)
	{
		if ((flag & shortMask) != 0)
		{
			if (offset >= size)
				return false;
			const int32 delta = static_cast<int32>(data[offset++]);
			coordinate += (flag & sameMask) != 0 ? delta : -delta;
		}
		else if ((flag & sameMask) == 0)
		{
			if (offset > size || size - offset < 2)
				return false;
			coordinate += readFontInt16(data + offset);
			offset += 2;
		}
		return true;
	}

	static float2 getGlyphPosition(const UIGlyphPoint& point)
	{
		float2 position;
		position._x = static_cast<float>(point._x);
		position._y = static_cast<float>(point._y);
		return position;
	}

	static float2 getGlyphMidpoint(const float2& first, const float2& second)
	{
		float2 position;
		position._x = (first._x + second._x) * 0.5f;
		position._y = (first._y + second._y) * 0.5f;
		return position;
	}

	static bool isSameGlyphPosition(const float2& first, const float2& second)
	{
		return first._x == second._x && first._y == second._y;
	}

	static void appendGlyphEdge(
		UIMsdfOutline& outline, const float2& start, const float2& control,
		const float2& end, EUIMsdfEdgeType type)
	{
		if (isSameGlyphPosition(start, end)
			&& (type == EUIMsdfEdgeType::Line || isSameGlyphPosition(start, control)))
			return;
		UIMsdfEdge edge;
		edge._start = start;
		edge._control = control;
		edge._end = end;
		edge._type = type;
		outline._edges.push_back(edge);
	}


	bool UIFontData::calcMsdfOutline(uint16 glyphIndex, UIMsdfOutline& outline)
	{
		Vector<UIGlyphPoint> points;
		Vector<uint16> contourEnds;
		const size_t size = _fontBytes.size();
		if (size < 12)
			return false;

		const byte* data = _fontBytes.data();
		if (readFontUint32(data) != 0x00010000)
			return false;

		const uint16 tableCount = readFontUint16(data + 4);
		if (tableCount == 0 || tableCount > (size - 12) / 16)
			return false;

		UIFontTable head;
		UIFontTable maxp;
		UIFontTable loca;
		UIFontTable glyf;
		if (findFontTable(data, size, tableCount, 0x68656164, head) == false || head._length < 54
			|| findFontTable(data, size, tableCount, 0x6D617870, maxp) == false || maxp._length < 6
			|| findFontTable(data, size, tableCount, 0x6C6F6361, loca) == false
			|| findFontTable(data, size, tableCount, 0x676C7966, glyf) == false)
			return false;

		const uint16 glyphCount = readFontUint16(data + maxp._offset + 4);
		const int16 locaFormat = readFontInt16(data + head._offset + 50);
		if (glyphIndex >= glyphCount || (locaFormat != 0 && locaFormat != 1))
			return false;

		const size_t entrySize = locaFormat == 0 ? 2 : 4;
		if (loca._length < (static_cast<size_t>(glyphCount) + 1) * entrySize)
			return false;

		const byte* entry = data + loca._offset + static_cast<size_t>(glyphIndex) * entrySize;
		const uint32 start = locaFormat == 0 ? static_cast<uint32>(readFontUint16(entry)) * 2 : readFontUint32(entry);
		const uint32 end = locaFormat == 0 ? static_cast<uint32>(readFontUint16(entry + 2)) * 2 : readFontUint32(entry + 4);
		if (start > end || end > glyf._length)
			return false;


		if (start != end)
		{
			const size_t glyphSize = end - start;
			if (glyphSize < 10)
				return false;

			const byte* glyph = data + glyf._offset + start;
			const int16 contourCount = readFontInt16(glyph);
			if (contourCount < 0)
				return false;

			size_t offset = 10;
			if (static_cast<size_t>(contourCount) > (glyphSize - offset) / 2)
				return false;

			contourEnds.resize(static_cast<size_t>(contourCount));
			uint32 pointCount = 0;
			for (uint32 index = 0; index < static_cast<uint32>(contourCount); ++index)
			{
				const uint16 endPoint = readFontUint16(glyph + offset);
				offset += 2;
				if (index > 0 && endPoint < pointCount)
					return false;
				contourEnds[index] = endPoint;
				pointCount = static_cast<uint32>(endPoint) + 1;
			}

			if (glyphSize - offset < 2)
				return false;

			const uint16 instructionLength = readFontUint16(glyph + offset);
			offset += 2;
			if (instructionLength > glyphSize - offset)
				return false;

			// Hinting instructions are skipped.
			offset += instructionLength;

			Vector<byte> flags;
			flags.resize(pointCount);
			uint32 flagIndex = 0;
			while (flagIndex < pointCount)
			{
				if (offset >= glyphSize)
					return false;

				const byte flag = glyph[offset++];
				uint32 repeatCount = 1;
				if ((flag & 0x08) != 0)
				{
					if (offset >= glyphSize)
						return false;

					repeatCount += glyph[offset++];
				}

				if (repeatCount > pointCount - flagIndex)
					return false;

				for (uint32 index = 0; index < repeatCount; ++index)
					flags[flagIndex++] = flag;
			}

			points.resize(pointCount);
			int32 x = 0;
			int32 y = 0;
			for (uint32 index = 0; index < pointCount; ++index)
			{
				if (readGlyphCoordinate(glyph, glyphSize, offset, flags[index], 0x02, 0x10, x) == false)
					return false;

				points[index]._x = x;
				points[index]._onCurve = (flags[index] & 0x01) != 0;
			}
			for (uint32 index = 0; index < pointCount; ++index)
			{
				if (readGlyphCoordinate(glyph, glyphSize, offset, flags[index], 0x04, 0x20, y) == false)
					return false;

				points[index]._y = y;
			}

			}

		UIMsdfOutline converted;
		size_t first = 0;
		for (size_t contour = 0; contour < contourEnds.size(); ++contour)
		{
			const size_t last = contourEnds[contour];
			if (last < first || last >= points.size())
				return false;

			float2 start;
			size_t begin = first;
			size_t end = last + 1;
			if (points[first]._onCurve)
			{
				start = getGlyphPosition(points[first]);
				++begin;
			}
			else if (points[last]._onCurve)
			{
				start = getGlyphPosition(points[last]);
				--end;
			}
			else
			{
				start = getGlyphMidpoint(getGlyphPosition(points[last]), getGlyphPosition(points[first]));
			}

			const size_t edgeStart = converted._edges.size();
			float2 current = start;
			float2 control;
			bool hasControl = false;
			for (size_t index = begin; index < end; ++index)
			{
				const UIGlyphPoint& point = points[index];
				const float2 position = getGlyphPosition(point);
				if (point._onCurve)
				{
					appendGlyphEdge(converted, current, control, position,
						hasControl ? EUIMsdfEdgeType::Quadratic : EUIMsdfEdgeType::Line);
					current = position;
					hasControl = false;
				}
				else
				{
					if (hasControl)
					{
						// Consecutive off-curve points imply an on-curve midpoint.
						const float2 midpoint = getGlyphMidpoint(control, position);
						appendGlyphEdge(converted, current, control, midpoint, EUIMsdfEdgeType::Quadratic);
						current = midpoint;
					}
					control = position;
					hasControl = true;
				}
			}
			appendGlyphEdge(converted, current, control, start,
				hasControl ? EUIMsdfEdgeType::Quadratic : EUIMsdfEdgeType::Line);
			if (converted._edges.size() == edgeStart)
				return false;
			converted._contourEnds.push_back(static_cast<uint32>(converted._edges.size() - 1));
			first = last + 1;
		}
		if (first != points.size())
			return false;
		outline = keyh::move(converted);
		return true;
	}
}
