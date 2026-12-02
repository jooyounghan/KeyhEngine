#pragma once
#include "EmitterData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class EmitterDataIndexer;

	class EmitterResourceManager : public ReflectiveResourceLoader<EmitterData>
	{
	public:
		EmitterResourceManager(
			IRhiDevice* rhiDevice
			, EmitterDataIndexer* emitterDataIndexer
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~EmitterResourceManager() override = default;

	private:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;
		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		EmitterDataIndexer* _emitterDataIndexer = nullptr;
	};
}
