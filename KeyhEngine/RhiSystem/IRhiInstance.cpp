#include "RhiSystemPch.h"
#include "IRhiInstance.h"

namespace keyh
{
	Ptr<IRhiDevice> IRhiInstance::createHighPerformanceDevice()
	{
		uint32 bestAdapterIndex = kInvalidUint32;
		const RhiAdapterInfo* bestAdapterInfo = nullptr;
		const uint32 adapterCount = getAdapterCount();

		for (uint32 adapterIndex = 0; adapterIndex < adapterCount; ++adapterIndex)
		{
			const RhiAdapterInfo* adapterInfo = getAdapterInfo(adapterIndex);
			if (adapterInfo == nullptr)
				continue;

			const bool isBetterAdapter = bestAdapterInfo == nullptr
				|| (bestAdapterInfo->isSoftware && adapterInfo->isSoftware == false)
				|| (bestAdapterInfo->isSoftware == adapterInfo->isSoftware
					&& adapterInfo->dedicatedVideoMemory > bestAdapterInfo->dedicatedVideoMemory);
			if (isBetterAdapter)
			{
				bestAdapterIndex = adapterIndex;
				bestAdapterInfo = adapterInfo;
			}
		}

		if (bestAdapterIndex == kInvalidUint32)
			return nullptr;

		return createDevice(bestAdapterIndex);
	}
}
