#include "RhiSystemPch.h"
#include "ShaderCommon.h"

namespace keyh
{
	ResourceID<ShaderTag> ShaderTag::getShaderID(const FlyweightStringA& shaderName)
	{
		return ResourceID<ShaderTag>(shaderName.getHash());
	}

	ResourceID<ShaderTag> ShaderTag::getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName)
	{
		return ResourceID<ShaderTag>(shaderName.getHash() ^ materialName.getHash());
	}

	StaticStringA ShaderTag::getShaderCacheName(ResourceID<ShaderTag> shaderID)
	{
		StaticBufferA<32> shaderCacheName;
		StrUtil::sizeToHexStr(static_cast<size_t>(shaderID), &shaderCacheName);
		return StaticStringA(shaderCacheName.getBuffer(), shaderCacheName.size());
	}
}
#include "generated/ShaderCommon.reflect_generated.cpp.inl"
