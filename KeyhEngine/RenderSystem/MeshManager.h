#pragma once
#include "MeshBinaryData.h"
#include "ReflectiveResourceLoader.h"
#include "RhiUploadManager.h"

namespace keyh
{
	class RhiUploadManager;

	// if possible generalize this to a generic buffer resource manager
	struct VertexBufferResource
	{
		Ptr<IRhiBuffer>		_uploadBuffer;
		Ptr<IRhiBuffer>		_defaultBuffer;
		RhiVertexBufferView _bufferView;
		RhiUploadTicket		_uploadTicket;
	};

	struct IndexBufferResource
	{
		Ptr<IRhiBuffer>		_uploadBuffer;
		Ptr<IRhiBuffer>		_defaultBuffer;
		RhiIndexBufferView _bufferView;
		RhiUploadTicket		_uploadTicket;
	};

	class IRhiDevice;

	class MeshManager : public ReflectiveResourceLoader<MeshBinaryData>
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
			, MeshBinaryData* resource
		) override;

		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, MeshBinaryData* resource
		) override;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiUploadManager*	_uploadManager = nullptr;

	private:
		using VertexBufferResourceMap = HashMap<FlyweightStringA, Vector<VertexBufferResource>>;
		using IndexBufferResourceMap = HashMap<FlyweightStringA, IndexBufferResource>;

	private:
		VertexBufferResourceMap	_vertexBufferResources;
		IndexBufferResourceMap	_indexBufferResources;
	};
}

