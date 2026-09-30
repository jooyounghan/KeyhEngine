#pragma once
namespace keyh
{
	class RhiBackendManager
	{
	public:
		RhiBackendManager() = default;
		~RhiBackendManager() = default;

	private:
		EBackendType _backendType = EBackendType::D3D12;

	public:
		EBackendType getBackendType() const { return _backendType; }
		const StaticStringA& getBackendTypeName() const;
	};
}

