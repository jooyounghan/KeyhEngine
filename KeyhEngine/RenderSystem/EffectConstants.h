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
	static const size_t kParticleUpdateGroupThreadCount = 32;
	KEYH_STATIC_ASSERT(kMaxParticleCount% kParticleUpdateGroupThreadCount == 0, "kMaxParticleCount must be divisible by kParticleUpdateGroupThreadCount");
#pragma endregion

#pragma region Effect Alias
	using EmitterIndex = uint16;
	using SpawnPointIndex = uint16;
#pragma endregion

#pragma region Effect Enmm
	enum class EmitterSpawnStatus : uint16
	{
		None				= 0,
		IsInfinite			= 1 << 0,
		IsInfiniteParticle	= 1 << 1,
		IsFirstSpawnDelayed	= 1 << 2,
	};

	enum class EmitterBlockStatus : uint16	
	{
		None				= 0,
		IsInitialized		= 1 << 0,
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

	struct EmitterBlockConstantData
	{
		// 0    =============================
		uint16				_emitterConstantDataIndex = kInvalidUint16;
		EmitterSpawnStatus	_spawnStatus = EmitterSpawnStatus::None;

		half				_spawnCountMin = half::Zero;
		half				_spawnCountMax = half::Zero;

		half				_spawnTermMIn = half::Zero;
		half				_spawnTermMax = half::Zero;

		half				_spawnDelayMin = half::Zero;
		half				_spawnDelayMax = half::Zero;
		// 16   =============================

		half				_padding1 = half::Zero;
		half				_spawnTime = half::Zero;

		half				_particleLifeTimeMin = half::Zero;
		half				_particleLifeTimeMax = half::Zero;

		uint16				_loopCount_spawnType = 0;
		uint16				_geometryType_spawnVolumeType = 0;

		uint32				_limitParticleCount = 0;
		// 32   =============================

		uint32				_emitterRandomSeed = 0;
		uint32				_padding2 = 0;
		uint32				_padding3 = 0;
		uint32				_padding4 = 0;
		// 48   =============================
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterBlockConstantData) % 16 == 0, "EmitterBlockConstantData must be 16 bytes aligned.");

	struct EmitterBlockData
	{
		// 0    =============================
		float3				_position		= float3(0.f);
		float3				_rotation		= float3(0.f);
		float3				_scale			= float3(1.f);

		float				_spawnRatio		= 0.f;
		float				_elapsedTime	= 0.f;

		uint16				_particleBlockOffset		= kInvalidUint16;
		uint16				_particleBlockOffsetPrev	= kInvalidUint16;
		// 48   =============================

		uint16				_emitterBlockConstantIndex	= 0;
		EmitterBlockStatus	_emitterBlockStatus			= EmitterBlockStatus::None;

		float				_padding1 = 0.f;
		float				_padding2 = 0.f;
		float				_padding3 = 0.f;
		// 64   =============================
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterBlockData) % 16 == 0, "EmitterBlockData must be 16 bytes aligned.");

	struct ParticleBlockData
	{
		// 0    =============================
		uint32	_spawnSequence = 0;
		uint32	_reclaimSequence = 0;
		float	_lastSpawnTime = 0.f;
		float	_lastReclaimTime = 0.f;
		// 16   =============================		
		uint32	_totalParticleCount = 0;
		uint32	_padding1 = 0;
		uint32	_padding2 = 0;
		uint32	_padding3 = 0;
		// 32   =============================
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

	struct EmitterWorkList
	{
		uint32 _emitterBlockIndex = 0;
		uint32 _localOffset = 0;
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
	};
}
