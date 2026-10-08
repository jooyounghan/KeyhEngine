#pragma once
namespace keyh
{
	class IRhiDevice;

	class IRhiInstance
	{
	public:
		IRhiInstance() = default;
		virtual ~IRhiInstance() = default;

		public:
			static Ptr<IRhiInstance> create(EBackendType backendType = EBackendType::D3D12);

	public:
		virtual bool initialize() = 0;

	public:
		inline OwnerVector<IRhiDevice>& getDevices() { return _devices; }

	protected:
		OwnerVector<IRhiDevice>	_devices;
	};
}

