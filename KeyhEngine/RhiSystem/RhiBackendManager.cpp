#include "RhiSystemPch.h"
#include "RhiBackendManager.h"

namespace keyh
{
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
