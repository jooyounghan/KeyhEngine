#pragma once

namespace keyh
{
#pragma region Effect Constants
	constexpr const size_t kMaxEmitterDataCount = 16;
	constexpr const size_t kMaxSpawnPointCount = 64;
	constexpr const size_t kMaxParticleCount = 65'536;
#pragma endregion

#pragma region Effect Alias
	using EmitterIndex = uint16;
	using SpawnPointIndex = uint16;

	class EmitterData;
	using EmitterDataList = StaticArray<EmitterData*, kMaxEmitterDataCount>;
#pragma endregion

	struct EmitterConstantData
	{
		uint32 _simulationMaterialBindlessIndex = 0;
		uint32 _renderMaterialBindlessIndex = 0;
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterConstantData) % 16 == 0, "EmitterConstantData must be 16 bytes aligned.");

	struct EmitterVariableData
	{
		uint16 _spawnPointOffset = 0;
		uint16 _spawnPointCount = 0;
		uint16 _spawnPointOffsetPrev = 0;
		uint16 _spawnPointCountPrev = 0;

		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterVariableData) % 16 == 0, "EmitterVariableData must be 16 bytes aligned.");

	struct SpawnPointData
	{
		float3	_position = float3(0.f);
		float3	_rotation = float3(0.f);
		float3	_scale = float3(1.f);
		float	_spawnRatio = 0;

		uint32	_padding1 = 0;
		uint32	_padding2 = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(SpawnPointData) % 16 == 0, "SpawnPointData must be 16 bytes aligned.");

	struct EmitterSimulationData
	{
		// can be packed into a single uint32, but for now we will keep them separate for clarity
		uint32 _particleLifeTimeRange = 0;
		uint32 _spawnTimeRange = 0;
		uint32 _isInfiniteParticle = 0;
		uint32 _isInfiniteLoop = 0;

		uint32 _loopTime = 0;
		uint32 _spawnVolumeType = 0;
		uint32 _spawnType = 0;
		uint32 _padding1 = 0;

		float4 _spawnVolumeParams = float4(0.f);
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterSimulationData) % 16 == 0, "EmitterSimulationData must be 16 bytes aligned.");

	struct ParticleData
	{
		half4 _position = half4(0.f);
		half4 _rotation = half4(0.f);

		half4 _scale = half4(1.f);
		half4 _velocity = half4(0.f);

		half4 _acceleration = half4(0.f);

		uint32 _spawnPointIndex = 0;
		uint32 _padding = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(ParticleData) % 16 == 0, "ParticleData must be 16 bytes aligned.");
}