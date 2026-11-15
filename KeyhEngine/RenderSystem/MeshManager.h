#pragma once
#include "MeshBinaryData.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class MeshManager : public ReflectiveResourceLoader<MeshBinaryData>
	{
	public:
		MeshManager(
			const utf8* relativePath
			, const utf8* fileExtension
		);
		~MeshManager() override = default;

	private:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, MeshBinaryData* resource
		) override;

		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, MeshBinaryData* resource
		) override;

	private:
		template<typename T>
		using BufferMap = HashMap<FlyweightStringA, Ptr<IRhiBuffer>>;

	};
}

