#pragma once
#include "EmitterData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class EmitterDataIndexer;
	class TextureManager;

	class EmitterResourceManager : public ReflectiveResourceLoader<EmitterData>
	{
	public:
		EmitterResourceManager(
			IRhiDevice* rhiDevice
			, const utf8* relativePath
			, const utf8* fileExtension
			, MaterialManager* materialManager
			, TextureManager* textureManager
		);
		~EmitterResourceManager() override = default;

	private:
		virtual bool onResourceLoad(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;
		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		SafeIndexGenerator	_emitterDataIndexGenerator;
		MaterialManager*	_materialManager = nullptr;
		TextureManager*		_textureManager = nullptr;
	};
}
