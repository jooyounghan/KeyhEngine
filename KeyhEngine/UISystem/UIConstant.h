#pragma once

namespace keyh
{
	constexpr const utf8 kUIFontRegisterFileName[] = "FontRegister";
	constexpr const utf8 kUIJsonExtension[] = ".json";

	constexpr const utf8 kForceRebuildUI[] = "ForceRebuildUI";

	constexpr const utf8 kButtonType[] = "Button";

	struct UIPropertyValue
	{
		inline static const FlyweightStringA Left		= FlyweightStringA("Left");
		inline static const FlyweightStringA Center		= FlyweightStringA("Center");
		inline static const FlyweightStringA Right		= FlyweightStringA("Right");
		inline static const FlyweightStringA Top		= FlyweightStringA("Top");
		inline static const FlyweightStringA Bottom		= FlyweightStringA("Bottom");
		inline static const FlyweightStringA None		= FlyweightStringA("None");
		inline static const FlyweightStringA Word		= FlyweightStringA("Word");
		inline static const FlyweightStringA Character	= FlyweightStringA("Character");
	};

}
