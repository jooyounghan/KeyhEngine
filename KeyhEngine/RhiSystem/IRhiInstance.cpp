#include "RhiSystemPch.h"
#include "IRhiInstance.h"
#include "D3D12Instance.h"
#include "VulkanInstance.h"

namespace keyh
{
	Ptr<IRhiInstance> IRhiInstance::create(EBackendType backendType)
	{
		switch (backendType)
		{
		case EBackendType::D3D12:
			return makePtr<IRhiInstance, D3D12Instance>();
		case EBackendType::Vulkan:
			return makePtr<IRhiInstance, VulkanInstance>();
		default:
			return {};
		}
	}
}
