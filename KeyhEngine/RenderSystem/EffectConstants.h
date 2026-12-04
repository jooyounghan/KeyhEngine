#pragma once

namespace keyh
{
#pragma region Effect Constants
	constexpr const size_t kMaxEmitterDataCount = 16;
	constexpr const size_t kEmitterEntryMutexCount = 4;
	KEYH_STATIC_ASSERT(kMaxEmitterDataCount% kEmitterEntryMutexCount == 0, "kMaxEmitterDataCount must be divisible by kEmitterEntryMutexCount");

	constexpr const size_t kMaxEmitterCount = 64;
	constexpr const size_t kMaxParticleCount = 65'536;
#pragma endregion

#pragma region ThreadCount
	static const size_t kParticleBlockUpdateThreadCount = 64;
#pragma endregion

#pragma region Effect Alias
	using EmitterIndex = uint16;
	using SpawnPointIndex = uint16;
#pragma endregion

#pragma region Effect Enmm
	enum class EmitterSpawnStatus : uint32
	{
		None = 0,
		IsInfinite = 1 << 0,
		IsInfiniteParticle = 1 << 1,
		IsFirstSpawnDelayed = 1 << 2,
	};
#pragma endregion

	struct EmitterConstantData
	{
		uint32 _simulationMaterialBindlessIndex = 0;
		uint32 _renderMaterialBindlessIndex = 0;
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterConstantData) % 16 == 0, "EmitterConstantData must be 16 bytes aligned.");

	struct EmitterSpawnData
	{
		EmitterSpawnStatus	_spawnStatus = EmitterSpawnStatus::None;
		half				_spawnCountMin = half::Zero;
		half				_spawnCountMax = half::Zero;

		half				_particleLifeTimeMin = half::Zero;
		half				_particleLifeTimeMax = half::Zero;
		half				_spawnTimeMin = half::Zero;
		half 				_spawnTimeMax = half::Zero;

		half				_spawnDelayMin = half::Zero;
		half				_spawnDelayMax = half::Zero;
		uint16				_loopCount = 0;
		uint16				_spawnVolumeType_spawnType = 0;

		half4				_spawnVolumeParams = half4::Zero;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterSpawnData) % 16 == 0, "EmitterSpawnData must be 16 bytes aligned.");

	struct EmitterBlockData
	{
		float3	_position = float3(0.f);
		float3	_rotation = float3(0.f);
		float3	_scale = float3(1.f);

		half	_spawnRatio = half::Zero;
		half	_timeRatio = half::Zero;
		half	_elapsedTime = half::Zero;		
		uint16	_emitterDataIndex = kInvalidUint16;
		uint16	_particleBlockOffset = kInvalidUint16;
		uint16	_particleBlockOffsetPrev = kInvalidUint16;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterBlockData) % 16 == 0, "EmitterBlockData must be 16 bytes aligned.");

	struct ParticleBlockData
	{
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
		uint32 _particleDataOffset = 0;
		uint32 _particleDataCount = 0;

		uint32 _allocatedParticleCount = 0;
		uint32 _totalParticleCount = 0;
		uint32 _spawnParticleCount = 0;
		uint32 _deadParticleCount = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(ParticleBlockData) % 16 == 0, "ParticleBlockData must be 16 bytes aligned.");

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