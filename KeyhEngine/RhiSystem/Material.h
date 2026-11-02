#pragma once

namespace keyh
{
	class MaterialLayout;

	class Material
	{
	public:
		explicit Material(IRhiDevice* rhiDevice, const MaterialLayout* materialLayout);
		~Material();

	public:
		Material(const Material&) = delete;
		Material& operator=(const Material&) = delete;

	public:
		Material(Material&&) = default;
		Material& operator=(Material&&) = default;

	private:
		const MaterialLayout* _materialLayout;

	private:
		// need to check thread safety if render thread and game thread access this memory block at the same time
		DynamicDataBuffer<byte> _cpuMaterialMemoryBlock;
		Ptr<IRhiBuffer>			_materialBuffer;
		Ptr<IRhiBufferView>		_materialBufferView;

	public:
		uint32 getMaterialIndex() const;
	};
}

