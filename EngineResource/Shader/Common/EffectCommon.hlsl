static const uint kMaxEmitterDataCount = 16;
static const uint kEmitterEntryMutexCount = 4;
static const uint kMaxEmitterCount = 64;
static const uint kMaxParticleCount = 65536;

static const uint kParticleBlockUpdateThreadCount = 64;

static const uint EmitterSpawnStatus_None                   = 0;
static const uint EmitterSpawnStatus_IsInfinite             = 1 << 0;
static const uint EmitterSpawnStatus_IsInfiniteParticle     = 1 << 1;
static const uint EmitterSpawnStatus_IsFirstSpawnDelayed    = 1 << 2;


static const uint EmitterSpawnVolumeType_Sphere             = 0;
static const uint EmitterSpawnVolumeType_Cube               = 1;
static const uint EmitterSpawnVolumeType_Cylinder           = 2;


static const uint EmitterSpawnType_SpawnByTime  = 0;
static const uint EmitterSpawnType_SpawnByDistance  = 1;

static const uint EmitterGeometryType_Quad  = 0;
static const uint EmitterGeometryType_Ribbon  = 1;
static const uint EmitterGeometryType_Beam  = 2;
static const uint EmitterGeometryType_Mesh  = 3;