#include "RhiSystemPch.h"
#include "ShaderCache.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(ShaderBlob)
	KEYH_REFLECT_DEFINE_BODY(ShaderCache)

	bool ShaderCache::loadFromBinary(const StaticStringA& binaryFilePath, ShaderCache& shaderCache)
	{
		if (FileUtil::isFileExist(binaryFilePath.c_str()) == false)
			return false;
		ReflectSerializer::deserializeFromBinary(binaryFilePath.c_str(), &shaderCache);
		return shaderCache.getShaderBlobs().empty() == false;
	}


	const ShaderBlob* ShaderCache::findShaderBlob(EShaderStage shaderStage) const
	{
		HashMap<EShaderStage, ShaderBlob>::ConstFindResult findResult = _shaderBlobs.find(shaderStage);
		return findResult.isFound() ? findResult.value() : nullptr;
	}
}
#include "generated/ShaderCache.reflect_generated.cpp.inl"
