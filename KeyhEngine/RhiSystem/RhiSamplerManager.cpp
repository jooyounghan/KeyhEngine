#include "RhiSystemPch.h"
#include "RhiSamplerManager.h"
#include "IRhiDevice.h"

namespace keyh
{
	RhiSamplerManager::RhiSamplerManager(IRhiDevice* rhiDevice)
	{
		KEYH_ASSERT(rhiDevice != nullptr, "Sampler manager requires an RHI device.");
		RhiSamplerDesc clampDesc;
		_linearClampSampler = rhiDevice->createSampler(clampDesc);
		KEYH_ASSERT(_linearClampSampler != nullptr && _linearClampSampler->isValid(), "Linear clamp sampler creation must succeed.");

		RhiSamplerDesc wrapDesc;
		wrapDesc._addressU = ESamplerAddressMode::Wrap;
		wrapDesc._addressV = ESamplerAddressMode::Wrap;
		wrapDesc._addressW = ESamplerAddressMode::Wrap;
		_linearWrapSampler = rhiDevice->createSampler(wrapDesc);
		KEYH_ASSERT(_linearWrapSampler != nullptr && _linearWrapSampler->isValid(), "Linear wrap sampler creation must succeed.");
	}

	uint32 RhiSamplerManager::getLinearClampSamplerIndex() const
	{
		return _linearClampSampler->getSamplerIndex();
	}

	uint32 RhiSamplerManager::getLinearWrapSamplerIndex() const
	{
		return _linearWrapSampler->getSamplerIndex();
	}
}
