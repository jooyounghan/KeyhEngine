#pragma once
#include "MeshData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class RhiUploadManager;
	class IRhiDevice;

	class MeshManager : public ReflectiveResourceLoader<MeshData>
	{
	public:
		MeshManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~MeshManager() override = default;

	private:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, MeshData* resource
		) override;

		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, MeshData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiUploadManager*	_uploadManager = nullptr;
	};
}

