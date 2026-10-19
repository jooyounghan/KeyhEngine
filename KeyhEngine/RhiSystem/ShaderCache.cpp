#include "RhiSystemPch.h"
#include "ShaderCache.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(ShaderBlob)
	KEYH_REFLECT_DEFINE_BODY(ShaderCache)


	const ShaderBlob* ShaderCache::findShaderBlob(EShaderStage shaderStage) const
	{
		HashMap<EShaderStage, ShaderBlob>::ConstFindResult findResult = _shaderBlobs.find(shaderStage);
		return findResult.isFound() ? findResult.value() : nullptr;
	}
}
#include "generated/ShaderCache.reflect_generated.cpp.inl"
