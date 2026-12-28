#pragma once
#include "IRhiSampler.h"

namespace keyh
{
	class IRhiDevice;

	class RhiSamplerManager
	{
	public:
		explicit RhiSamplerManager(IRhiDevice* rhiDevice);

	public:
		uint32 getLinearClampSamplerIndex() const;
		uint32 getLinearWrapSamplerIndex() const;

	private:
		Ptr<IRhiSampler> _linearClampSampler;
		Ptr<IRhiSampler> _linearWrapSampler;
	};
}
