#pragma once

namespace keyh
{
	struct UIFontMetrics
	{
		uint32	_unitsPerEm = 0;
		float	_ascent = 0.0f;
		float	_descent = 0.0f;
		float	_lineGap = 0.0f;
	};

	struct UIFontData
	{
		Vector<byte>			_fontBytes;
		UIFontMetrics			_metrics;

		static Ptr<UIFontData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* extension
		);
	};
}
