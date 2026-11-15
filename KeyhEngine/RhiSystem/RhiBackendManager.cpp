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
			return nullptr;
		}
	}

	const StaticStringA& RhiBackendManager::getBackendTypeName(EBackendType backendType)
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
}
