#include "UISystemPch.h"
#include "UIFontData.h"
#include "UIFontLoader.h"

namespace keyh
{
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
		return UIFontLoader::loadFromFile(path.getBuffer(), *font.get()) ? keyh::move(font) : nullptr;
	}

}
