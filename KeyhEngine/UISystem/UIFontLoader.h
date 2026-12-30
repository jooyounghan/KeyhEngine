#pragma once
#include "UIFontData.h"

namespace keyh
{
	class UIFontLoader
	{
	public:
		static bool loadFromFile(const utf8* filePath, UIFontData& fontData);
	};
}
