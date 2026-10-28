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
		inline EBackendType		getBackendType() const { return _backendType; }

	public:
		static const StaticStringA&		getBackendTypeName(EBackendType backendType);

	public:
		Ptr<IRhiInstance> createInstance() const;
	};
}

