#pragma once
#include "RhiEnum.h"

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

	class IRhiSampler
	{
	public:
		IRhiSampler(const RhiSamplerDesc& desc);
		virtual ~IRhiSampler() = default;

	public:
		inline const RhiSamplerDesc& getDesc() const { return _desc; }

	protected:
		RhiSamplerDesc _desc;

	public:
		virtual bool isValid() const = 0;
		virtual uint32 getSamplerIndex() const = 0;
	};
}
