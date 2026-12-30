#include "UISystemPch.h"
#include "UIFontLoader.h"
#include "File.h"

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

	bool UIFontLoader::loadFromFile(const utf8* filePath, UIFontData& fontData)
	{
		File file;
		if (filePath == nullptr || file.load(filePath) == false)
			return false;

		const byte* data = reinterpret_cast<const byte*>(file.getStringBuffer());
		const size_t size = file.getFileSize();
		if (data == nullptr || size < 12 || size > kInvalidUint32)
			return false;

		// TrueType outlines in an sfnt container, version 1.0.
		if (readFontUint32(data) != 0x00010000)
			return false;

		const uint16 tableCount = readFontUint16(data + 4);
		if (tableCount == 0 || static_cast<size_t>(tableCount) > (size - 12) / 16)
			return false;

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
			return false;

		const uint16 unitsPerEm = readFontUint16(data + head._offset + 18);
		const uint16 glyphCount = readFontUint16(data + maxp._offset + 4);
		const uint16 metricCount = readFontUint16(data + hhea._offset + 34);
		const int16 locaFormat = readFontInt16(data + head._offset + 50);
		if (unitsPerEm < 16 || unitsPerEm > 16384 || glyphCount == 0 || metricCount == 0
			|| metricCount > glyphCount || (locaFormat != 0 && locaFormat != 1))
			return false;

		const size_t requiredMetrics = static_cast<size_t>(metricCount) * 4 + static_cast<size_t>(glyphCount - metricCount) * 2;
		const size_t requiredLoca = (static_cast<size_t>(glyphCount) + 1) * (locaFormat == 0 ? 2 : 4);
		if (hmtx._length < requiredMetrics || loca._length < requiredLoca)
			return false;

		UIFontData result;
		result._metrics._unitsPerEm = unitsPerEm;
		result._metrics._ascent = static_cast<float>(readFontInt16(data + hhea._offset + 4));
		result._metrics._descent = -static_cast<float>(readFontInt16(data + hhea._offset + 6));
		result._metrics._lineGap = static_cast<float>(readFontInt16(data + hhea._offset + 8));
		result._fontBytes.resize(size);
		memcpy(result._fontBytes.data(), data, size);
		fontData = keyh::move(result);

		return true;
	}
}
