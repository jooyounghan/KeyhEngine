#pragma once

#include "RhiEnum.h"
#include "IRhiBindlessHandle.h"

namespace keyh
{
	struct RhiSamplerDesc
	{
		uint32				_shaderRegister = 0;
		uint32				_registerSpace = 0;
		EFilterType			_filter = EFilterType::MinMagMipLinear;
		ESamplerAddressMode _addressU = ESamplerAddressMode::Clamp;
		ESamplerAddressMode _addressV = ESamplerAddressMode::Clamp;
		ESamplerAddressMode _addressW = ESamplerAddressMode::Clamp;
		EComparisonFunction _comparisonFunc = EComparisonFunction::Never;
		EShaderStage		_stageFlags = EShaderStage::All;
	};

	class IRhiSampler : public IRhiBindlessHandle
	{
	public:
		IRhiSampler(const RhiSamplerDesc& desc);
		~IRhiSampler() override = default;

	public:
		inline bool isValid() const { return _descriptorIndex != kInvalidUint32; }
		inline const RhiSamplerDesc& getDesc() const { return _desc; }

	protected:
		RhiSamplerDesc _desc;
	};
}
