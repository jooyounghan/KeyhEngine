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

	KEYH_REFLECT_ENUM
	enum class EmitterSpawnType : uint8
	{
		SpawnByTime,
		SpawnByDistance,
	};

	KEYH_REFLECT_ENUM
	enum class EmitterGeometryType : uint8
	{
		Quad,
		Ribbon,
		Beam,
		Mesh,
	};
 }
#include "generated/EffectEnum.reflect_generated.inl"
