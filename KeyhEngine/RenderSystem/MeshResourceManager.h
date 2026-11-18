#pragma once
#include "MeshData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class RhiUploadManager;
	class IRhiDevice;

	class MeshResourceManager : public ReflectiveResourceLoader<MeshData>
	{
	public:
		MeshResourceManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~MeshResourceManager() override = default;

	private:
		template<typename T>
		bool createVertexBufferResource(
			const Vector<T>& data
			, uint32 strideInBytes
			, VertexBufferResource& result
		);

		bool createIndexBufferResource(
			const Vector<uint32>& data
			, IndexBufferResource& result
		);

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

