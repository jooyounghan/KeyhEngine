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
		const StaticStringA& getBackendTypeName(EBackendType backendType) const;
		Vector<EBackendType> getSupportedBackendTypes() const;
		StaticStringA getBackendBinaryDirectoryPath(const StaticStringA& directoryPath, EBackendType backendType) const;
		StaticStringA getBackendBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* fileExtension, EBackendType backendType) const;
		Ptr<IRhiInstance> createInstance() const;
	};
}

