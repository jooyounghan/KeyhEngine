#pragma once
namespace keyh
{
	class IRhiInstance;

	class RhiBackendManager
	{
	public:
		RhiBackendManager(EBackendType backendType = EBackendType::D3D12)
			: _backendType(backendType)
		{}
		~RhiBackendManager() = default;

	private:
		EBackendType _backendType = EBackendType::D3D12;

	public:
		EBackendType getBackendType() const { return _backendType; }
		const StaticStringA& getBackendTypeName() const;
		Ptr<IRhiInstance> createInstance() const;
	};
}

