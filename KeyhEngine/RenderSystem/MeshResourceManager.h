#pragma once
#include "MeshData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class MaterialManager;
	class RhiUploadManager;

	class MeshResourceManager : public ReflectiveResourceLoader<MeshData>
	{
	public:
		MeshResourceManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
			, MaterialManager* materialManager
		);
		~MeshResourceManager() override = default;

	private:
		template<typename T>
		bool createVertexBuffer(
			const Vector<T>& data
			, uint32 strideInBytes
			, RhiVertexBuffer& result
		);

		bool createIndexBuffer(
			const Vector<uint32>& data
			, RhiIndexBuffer& result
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
		MaterialManager*	_materialManager = nullptr;
	};
}

