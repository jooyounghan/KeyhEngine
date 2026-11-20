#pragma once
#include "RhiUploadTicket.h"

namespace keyh
{
	class MaterialData;

	class Material
	{
		friend class MaterialManager;

	public:
		explicit Material(
			IRhiDevice* rhiDevice,
			const MaterialData* materialData 
		);
		~Material();

	public:
		Material(const Material&) = delete;
		Material& operator=(const Material&) = delete;

	public:
		Material(Material&&) = default;
		Material& operator=(Material&&) = default;

	private:
		const MaterialData* _materialData;

	private:
		// need to check thread safety if render thread and game thread access this memory block at the same time
		DynamicDataBuffer<byte> _cpuMaterialMemoryBlock;

	private:
		RhiUploadTicket					_uploadTicket;
		Ptr<IRhiBuffer>					_materialBuffer;
		Ptr<IRhiBindlessHandle>			_materialBufferBindlessHandle;

	public:
		inline IRhiBuffer* getMaterialBuffer() const { return _materialBuffer.get(); }
		inline const MaterialData* getMaterialData() const { return _materialData; }

	public:
		uint32 getMaterialIndex() const;
	};
}

