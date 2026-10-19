#include "RhiSystemPch.h"
#include "RhiBackendManager.h"
#include "D3D12Instance.h"

namespace keyh
{
	Ptr<IRhiInstance> RhiBackendManager::createInstance() const
	{
		switch (_backendType)
		{
		case EBackendType::D3D12:
			return makePtr<IRhiInstance, D3D12Instance>();
		default:
			return {};
		}
	}

	const StaticStringA& RhiBackendManager::getBackendTypeName(EBackendType backendType) const
	{
		static const StaticStringA D3D12String("D3D12");
		static const StaticStringA UnknownString("Unknown");

		switch (backendType)
		{
		case EBackendType::D3D12:
			return D3D12String;
		default:
			return UnknownString;
		}
	}

	StaticStringA RhiBackendManager::getBackendBinaryDirectoryPath(const StaticStringA& directoryPath, EBackendType backendType) const
	{
		StaticBufferA<kMaxPathLength> binaryPath;
		binaryPath.format("%s\\Binary\\%s", directoryPath.c_str(), getBackendTypeName(backendType).c_str());
		return StaticStringA(binaryPath.getBuffer(), binaryPath.size());
	}

	StaticStringA RhiBackendManager::getBackendBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* fileExtension, EBackendType backendType) const
	{
		StaticBufferA<kMaxPathLength> backendBinaryFilePath;
		backendBinaryFilePath.format("%s\\Binary\\%s\\%s%s", directoryPath.c_str(), getBackendTypeName(backendType).c_str(), fileName, fileExtension);
		return StaticStringA(backendBinaryFilePath.getBuffer(), backendBinaryFilePath.size());
	}
}
