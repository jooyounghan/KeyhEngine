#include "RhiSystemPch.h"
#include "RhiBackendManager.h"
#include "D3D12Instance.h"
#include "VulkanInstance.h"

namespace keyh
{
	Ptr<IRhiInstance> RhiBackendManager::createInstance() const
	{
		switch (_backendType)
		{
		case EBackendType::D3D12:
			return makePtr<IRhiInstance, D3D12Instance>();
		case EBackendType::Vulkan:
			return makePtr<IRhiInstance, VulkanInstance>();
		default:
			return {};
		}
	}

	const StaticStringA& RhiBackendManager::getBackendTypeName() const
	{
		static const StaticStringA D3D12String("D3D12");
		static const StaticStringA VulkanString("Vulkan");
		static const StaticStringA MetalString("Metal");
		static const StaticStringA UnknownString("Unknown");

		switch (_backendType)
		{
		case EBackendType::D3D12:
			return D3D12String;
		case EBackendType::Vulkan:
			return VulkanString;
		case EBackendType::Metal:
			return MetalString;
		default:
			return UnknownString;
		}
	}
}
