#pragma once
namespace keyh
{
	KEYH_REFLECT_ENUM
	enum class EmitterSpawnVolumeType : uint8
	{
		Sphere,
		Cube,
		Cylinder,
	};
 }
#include "generated/EffectEnum.reflect_generated.inl"
