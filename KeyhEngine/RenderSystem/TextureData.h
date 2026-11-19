#pragma once
namespace keyh
{
	struct TextureData
	{
		Vector<byte>	_data;

		static Ptr<TextureData> loadFromFile(
			const StaticStringA& directory
			, const utf8* fileName
			, const utf8* fileExtension
		);
	};
}

