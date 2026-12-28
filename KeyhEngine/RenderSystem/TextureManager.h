#pragma once
#include "TextureData.h"
#include "RawResourceLoader.h"

namespace keyh
{

	class TextureManager : public RawResourceLoader<TextureData>
	{
	public:
		TextureManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~TextureManager() override;

	private:
		virtual bool onResourceLoad(
			const FlyweightStringA& resourceName
			, TextureData* resource
		) override;
	public:
		// Resolve and retain the shared CPU resource without requesting a GPU upload.
		bool prepareTexture(TextureData* texture);
		// Requires prepared CPU data. Queue work on the upload owner's thread; wait once per batch.
		bool initializeTextureGpuData(TextureData* texture);

	private:
		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, TextureData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiUploadManager*	_uploadManager = nullptr;
	};
}

