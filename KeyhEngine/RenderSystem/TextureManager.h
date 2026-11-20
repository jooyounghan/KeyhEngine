#pragma once
#include "TextureData.h"
#include "RawResourceLoader.h"

namespace keyh
{
	class RhiUploadManager;

	class TextureManager : public RawResourceLoader<TextureData>
	{
	public:
		TextureManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~TextureManager() override = default;

	private:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, TextureData* resource
		) override;

		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, TextureData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiUploadManager*	_uploadManager = nullptr;
	};
}

