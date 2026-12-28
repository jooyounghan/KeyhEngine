#pragma once
#include "EffectEnum.h"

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
	using EmitterCommandKey = uint64;
	KEYH_STATIC_ASSERT(static_cast<uint32>(EmitterGeometryType::Mesh) < 16, "Render geometry types must fit four bits.");
#pragma endregion

#pragma region Effect Enmm
	enum class EmitterSpawnStatus : uint16
	{
		None				= 0,
		IsInfinite			= 1 << 0,
		IsInfiniteParticle	= 1 << 1,
		IsFirstSpawnDelayed	= 1 << 2,
	};

	enum class EmitterBlockStatus : uint32
	{
		None				= 0,
		IsActive			= 1 << 0,
		IsInitialized		= 1 << 1,
	};

	enum class ParticleDataStatus : uint32
	{
		None = 0,
		Alive = 1 << 0,
	};
#pragma endregion

	struct EmitterConstantData
	{
		// 0    =============================
		EmitterSpawnStatus	_spawnStatus = EmitterSpawnStatus::None;
		uint16				_padding1 = 0;
		uint16				_loopCount_spawnType = 0;
		uint16				_geometryType_spawnVolumeType = 0;

		half				_spawnCountMin = half::Zero;
		half				_spawnCountMax = half::Zero;
		half				_spawnTermMin = half::Zero;
		half				_spawnTermMax = half::Zero;
		// 16   =============================
		half				_spawnDelayMin = half::Zero;
		half				_spawnDelayMax = half::Zero;
		half				_particleLifeTimeMin = half::Zero;
		half				_particleLifeTimeMax = half::Zero;
		uint32				_limitParticleCount = 0;
		uint32				_padding2 = 0;
		EmitterCommandKey	_simulationCommandKey = 0;
		// 32   =============================
		EmitterCommandKey	_renderCommandKey = kInvalidUint64;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterConstantData) == 48, "EmitterConstantData must match the GPU structured buffer stride.");

	struct GpuFlipbookTextureData
	{
		uint32 _textureIndex = kInvalidUint32;
		uint32 _flipbookParams = 0;

		static uint32 encodeFlipbookParams(uint8 columns, uint8 rows, bool isFrameBlendingEnabled)
		{
			return static_cast<uint32>(columns)
				| (static_cast<uint32>(rows) << 8)
				| (static_cast<uint32>(isFrameBlendingEnabled) << 16);
		}
	};
	KEYH_STATIC_ASSERT(sizeof(GpuFlipbookTextureData) == 8, "Flipbook texture data must match the GPU layout.");

	struct EmitterConstantRenderData
	{
		half4 _baseColor			= half4(1.f);
		half4 _emissiveColor		= half4(0.f, 0.f, 0.f, 1.f);
		float _emissiveBrightness	= 1.f;
		GpuFlipbookTextureData _baseTexture;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterConstantRenderData) == 28, "EmitterConstantRenderData must match the GPU structured buffer stride.");

	struct EmitterBlockData
	{
		// 0    =============================
		float3				_position		= float3(0.f);
		float3				_rotation		= float3(0.f);
		float3				_scale			= float3(1.f);

		float				_spawnRatio		= 0.f;
		float				_elapsedTime	= 0.f;

		uint16				_blockDataOffsetPrev	= kInvalidUint16;
		uint16				_emitterDataIndex = kInvalidUint16;
		// 48   =============================
		uint32				_emitterRandomSeed = 0;
		EmitterBlockStatus	_emitterBlockStatus = EmitterBlockStatus::None;
		uint32				_simulationMaterialIndex = kInvalidUint32;
		uint32				_renderMaterialIndex = kInvalidUint32;
	};
	KEYH_STATIC_ASSERT(sizeof(EmitterBlockData) == 64, "EmitterBlockData must match the GPU structured buffer stride.");

	struct ParticleBlockData
	{
		// 0    =============================
		uint32	_spawnSequence = 0;
		uint32	_reclaimSequence = 0;
		float	_lastSpawnTime = 0.f;
		float	_lastReclaimTime = 0.f;
		// 16    =============================
		// The following five fields are also indexed draw arguments.
		uint32	_indexCountPerInstance = 0;
		uint32	_totalParticleCount = 0;
		uint32	_startIndexLocation = 0;
		int32	_baseVertexLocation = 0;
		// 32   =============================
		uint32	_particleDataOffset = kInvalidUint32;
		uint32	_particleDataLoadOffsetPrev = kInvalidUint32;
		uint32	_survivedParticleCount = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(ParticleBlockData) == 44, "ParticleBlockData must match the GPU structured buffer stride.");
	KEYH_STATIC_ASSERT(offsetof(ParticleBlockData, _indexCountPerInstance) == sizeof(uint32) * 4, "Particle block draw arguments must follow the spawn state.");
	KEYH_STATIC_ASSERT(offsetof(ParticleBlockData, _totalParticleCount) == offsetof(ParticleBlockData, _indexCountPerInstance) + offsetof(RhiIndirectDrawIndexedArguments, _instanceCount), "Particle count must also be the indirect instance count.");
	KEYH_STATIC_ASSERT(offsetof(ParticleBlockData, _particleDataOffset) == offsetof(ParticleBlockData, _indexCountPerInstance) + offsetof(RhiIndirectDrawIndexedArguments, _startInstanceLocation), "Particle offset must also be the indirect first instance.");

	struct EffectCounter
	{
		uint32 _indexCountPerInstance = 6;
		uint32 _particleCounter = 0;
		uint32 _startIndexLocation = 0;
		int32 _baseVertexLocation = 0;
		uint32 _startInstanceLocation = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(EffectCounter) == sizeof(RhiIndirectDrawIndexedArguments), "Effect counter must match indexed draw arguments.");
	KEYH_STATIC_ASSERT(offsetof(EffectCounter, _particleCounter) == offsetof(RhiIndirectDrawIndexedArguments, _instanceCount), "Particle counter must match the indirect instance count.");

	struct EffectSimulationMaterialWorkListRange
	{
		uint32 _workListOffset = kInvalidUint32;
		uint32 _workListCount = 0;
		uint32 _dispatchGroupCountY = 1;
		uint32 _dispatchGroupCountZ = 1;
	};
	KEYH_STATIC_ASSERT(sizeof(EffectSimulationMaterialWorkListRange) == sizeof(uint32) * 4, "Simulation material work-list range must match the GPU structured buffer stride.");
	KEYH_STATIC_ASSERT(sizeof(EffectSimulationMaterialWorkListRange) == sizeof(uint32) + sizeof(RhiIndirectDispatchArguments), "Simulation material work-list range must contain an offset followed by tightly packed indirect dispatch arguments.");

	struct EffectRenderMaterialWorkListRange
	{
		uint32							_workListOffset = 0;
		RhiIndirectDrawIndexedArguments _drawArguments = {};
	};
	KEYH_STATIC_ASSERT(offsetof(EffectRenderMaterialWorkListRange, _drawArguments) == sizeof(uint32), "Render draw arguments must follow the work-list offset.");
	KEYH_STATIC_ASSERT(sizeof(EffectRenderMaterialWorkListRange) == sizeof(uint32) + sizeof(RhiIndirectDrawIndexedArguments), "Render work-list range must match the GPU layout.");

	struct EmitterWorkList
	{
		uint32 _emitterBlockIndex = 0;
		uint32 _localOffset = 0;
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
	};

	struct ParticleData
	{
		half4 _position = half4(0.f);
		half4 _rotation = half4(0.f);

		half4 _scale = half4(1.f);
		half4 _velocity = half4(0.f);

		half4 _acceleration = half4(0.f);

		uint32 _emitterBlockIndex = 0;
		ParticleDataStatus _particleDataStatus = ParticleDataStatus::None;
		float _particleLifeTime = 0.f;
		float _elapsedTime = 0.f;
	};
	KEYH_STATIC_ASSERT(sizeof(ParticleData) == 56, "ParticleData must match the GPU structured buffer stride.");


}
