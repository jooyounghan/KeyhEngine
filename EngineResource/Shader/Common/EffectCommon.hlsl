static const uint kMaxEmitterDataCount = 16;
static const uint kEmitterEntryMutexCount = 4;
static const uint kMaxEmitterCount = 64;
static const uint kMaxParticleCount = 65536;

static const uint kParticleBlockUpdateThreadCount = 64;
static const uint kParticleUpdateGroupThreadCount = 32;

static const uint EmitterSpawnStatus_None                       = 0;
static const uint EmitterSpawnStatus_IsInfinite                 = 1 << 0;
static const uint EmitterSpawnStatus_IsInfiniteParticle         = 1 << 1;
static const uint EmitterSpawnStatus_IsFirstSpawnDelayed        = 1 << 2;

static const uint EmitterBlockStatus_None                       = 0;
static const uint EmitterBlockStatus_IsInitialized              = 1 << 0;

static const uint EmitterSpawnVolumeType_Sphere             = 0;
static const uint EmitterSpawnVolumeType_Cube               = 1;
static const uint EmitterSpawnVolumeType_Cylinder           = 2;


static const uint EmitterSpawnType_SpawnByTime      = 0;
static const uint EmitterSpawnType_SpawnByDistance  = 1;

static const uint EmitterGeometryType_Quad      = 0;
static const uint EmitterGeometryType_Ribbon    = 1;
static const uint EmitterGeometryType_Beam      = 2;
static const uint EmitterGeometryType_Mesh      = 3;

struct GpuEmitterConstantData
{
// 0    =============================
    uint16_t    _spawnStatus;
    uint16_t    _padding1;
    uint16_t    _loopCount_spawnType;
    uint16_t    _geometryType_spawnVolumeType;

    float16_t   _spawnCountMin;
    float16_t   _spawnCountMax;
    float16_t   _spawnTermMin;
    float16_t   _spawnTermMax;
// 16   ==============================
    float16_t   _spawnDelayMin;
    float16_t   _spawnDelayMax;
    float16_t   _particleLifeTimeMin;
    float16_t   _particleLifeTimeMax;
    uint        _limitParticleCount;
    uint        _padding2;
// 32   =============================
};

struct GpuEmitterBlockConstantData
{
// 0    =============================
    uint16_t    _emitterConstantIndex;
    float16_t   _padding1;
    uint        _emitterRandomSeed;
    uint        _simulationCommandKey;
    uint        _renderCommandKey;
// 16   =============================
};

struct GpuEmitterBlockData
{
// 0    =============================
    float3	    _position;
    float3	    _rotation;
    float3	    _scale;

    float   	_spawnRatio;
    float	    _elapsedTime;

    uint16_t	_particleBlockOffset;
    uint16_t	_particleBlockOffsetPrev;
// 48   =============================

    uint16_t    _emitterBlockConstantIndex;
    uint16_t    _emitterBlockStatus;

    float       _padding1;
    float       _padding2;
    float	    _padding3;
// 64   =============================
};

struct GpuParitcleBlockData
{
// 0    =============================
    uint        _spawnSequence;
    uint        _reclaimSequence;
    float       _lastSpawnTime;
    float       _lastReclaimTime;
// 16   =============================
    uint        _totalParticleCount;
    uint        _particleDataOffsetPrev;
    uint        _particleDataOffset;
    uint        _padding3;
// 32   =============================
};
