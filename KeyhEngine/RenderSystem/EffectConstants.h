#pragma once

namespace keyh
{
	constexpr const size_t kMaxEmitterCount = 16;
	constexpr const size_t kMaxParticleCount = 1024;

	struct GpuEmitterData
	{
		uint32 _simulationMaterialBindlessIndex = 0;
		uint32 _renderMaterialBindlessIndex = 0;
		uint32 _particleLifeTimeRange = 0;
		uint32 _spawnTimeRange = 0;

		// can be packed into a single uint32, but for now we will keep them separate for clarity
		uint32 _isInfiniteParticle = 0;
		uint32 _isInfiniteLoop = 0;
		uint32 _loopTime = 0;
		uint32 _spawnVolumeType = 0;

		uint32 _spawnType = 0;
		uint32 _padding1 = 0;
		uint32 _padding2 = 0;
		uint32  _padding3 = 0;

		float4 _spawnVolumeParams = float4(0.f);		
	};
	KEYH_STATIC_ASSERT(sizeof(GpuEmitterData) % 16 == 0, "GpuEmitterData must be 16 bytes aligned.");

	struct GpuParticleData
	{
		half4 _position = half4(0.f);
		half4 _rotation = half4(0.f);

		half4 _scale = half4(1.f);
		half4 _velocity = half4(0.f);

		half4 _acceleration = half4(0.f);

		uint32 _emitterIndex = 0;
		uint32 _padding = 0;
	};
	KEYH_STATIC_ASSERT(sizeof(GpuParticleData) % 16 == 0, "GpuParticleData must be 16 bytes aligned.");

}