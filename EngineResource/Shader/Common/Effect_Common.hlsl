struct EffectVertexData
{
    float3 _position;
    float2 _texCoord;
};

// Indexed quad corners: bottom-left, top-left, top-right, bottom-right.
EffectVertexData decodeVertexData(uint vertexId)
{
    EffectVertexData output;
    output._position = float3(
        (vertexId == 2u || vertexId == 3u) ? 1.f : -1.f,
        (vertexId == 1u || vertexId == 2u) ? 1.f : -1.f,
        0.f);
    output._texCoord = output._position.xy * float2(0.5f, -0.5f) + 0.5f;
    return output;
}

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
static const uint EmitterBlockStatus_IsActive                   = 1 << 0;
static const uint EmitterBlockStatus_IsInitialized              = 1 << 1;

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
    uint64_t    _simulationCommandKey;
    uint64_t    _renderCommandKey;
};

struct GpuFlipbookTextureData
{
    uint _textureIndex;
    uint _flipbookParams;
};

uint getFlipbookColumns(GpuFlipbookTextureData data) { return data._flipbookParams & 0xffu; }
uint getFlipbookRows(GpuFlipbookTextureData data) { return (data._flipbookParams >> 8u) & 0xffu; }
bool isFlipbookFrameBlendingEnabled(GpuFlipbookTextureData data) { return (data._flipbookParams & (1u << 16u)) != 0u; }

uint getFlipbookFrameIndex(GpuFlipbookTextureData flipbook, float frameProgress)
{
    const uint frameCount = getFlipbookColumns(flipbook) * getFlipbookRows(flipbook);
    const uint frameIntervalCount = isFlipbookFrameBlendingEnabled(flipbook) ? frameCount - 1u : frameCount;
    return min(uint(saturate(frameProgress) * float(frameIntervalCount)), frameCount - 1u);
}

float4 sampleFlipbookTexture(GpuFlipbookTextureData flipbook, uint samplerIndex, float2 texCoord, float frameProgress)
{
    if (flipbook._textureIndex == 0xffffffffu)
        return float4(1.f, 1.f, 1.f, 1.f);

    const uint columns = getFlipbookColumns(flipbook);
    const uint rows = getFlipbookRows(flipbook);
    const uint frameCount = columns * rows;

    const float framePosition = saturate(frameProgress) * float(frameCount - 1u);
    const uint frameIndex = getFlipbookFrameIndex(flipbook, frameProgress);
    const float2 cellSize = rcp(float2(columns, rows));

    Texture2D<float4> baseTexture = ResourceDescriptorHeap[NonUniformResourceIndex(flipbook._textureIndex)];
    SamplerState textureSampler = SamplerDescriptorHeap[samplerIndex];
    const float2 frameUv = (float2(frameIndex % columns, frameIndex / columns) + texCoord) * cellSize;
    float4 textureColor = baseTexture.Sample(textureSampler, frameUv);
    if (isFlipbookFrameBlendingEnabled(flipbook) && frameIndex + 1u < frameCount)
    {
        const uint nextFrame = frameIndex + 1u;
        const float2 nextUv = (float2(nextFrame % columns, nextFrame / columns) + texCoord) * cellSize;
        textureColor = lerp(textureColor, baseTexture.Sample(textureSampler, nextUv), frac(framePosition));
    }
    return textureColor;
}

struct GpuEmitterConstantRenderData
{
    float16_t4  _baseColor;
    float16_t4  _emissiveColor;
    float       _emissiveBrightness;
    GpuFlipbookTextureData _baseTexture;
};

struct GpuEmitterBlockData
{
// 0    =============================
    float3	    _position;
    float3	    _rotation;
    float3	    _scale;

    float   	_spawnRatio;
    float	    _elapsedTime;

    uint16_t	_blockDataOffsetPrev;
    uint16_t    _emitterDataIndex;
// 48   =============================
    uint        _emitterRandomSeed;
    uint        _emitterBlockStatus;
    uint        _simulationMaterialIndex;
    uint        _renderMaterialIndex;
};

struct GpuParitcleBlockData
{
// 0    =============================
    uint    _spawnSequence;
    uint    _reclaimSequence;
    float   _lastSpawnTime;
    float   _lastReclaimTime;
// 16   =============================
    // The following five fields are also indexed draw arguments.
    uint    _indexCountPerInstance;
    uint    _totalParticleCount;
    uint    _startIndexLocation;
    int     _baseVertexLocation;
// 32   =============================
    uint    _particleDataOffset;
    uint    _particleDataLoadOffsetPrev;
    uint    _surviveParticleCount;
};

struct GpuEffectCounter
{
    uint _indexCountPerInstance;
    uint _particleCounter;
    uint _startIndexLocation;
    int  _baseVertexLocation;
    uint _startInstanceLocation;
};

struct GpuEffectSimulationMaterialWorkListRange
{
    uint _workListOffset;
    uint _workListCount;
    uint _dispatchGroupCountY;
    uint _dispatchGroupCountZ;
};

struct GpuEffectRenderMaterialWorkListRange
{
    uint _workListOffset;
    uint _indexCountPerInstance;
    uint _instanceCount;
    uint _startIndexLocation;
    int  _baseVertexLocation;
    uint _startInstanceLocation;
};

struct GpuEmitterWorkList
{
    uint _emitterBlockIndex;
    uint _localOffset;
    uint _padding1;
    uint _padding2;
};

static const uint ParticleDataStatus_None = 0;
static const uint ParticleDataStatus_Alive = 1 << 0;

struct GpuParticleData
{
    float16_t4  _position;
    float16_t4  _rotation;

    float16_t4  _scale;
    float16_t4  _velocity;

    float16_t4  _acceleration;

    uint        _emitterBlockIndex;
    uint        _particleDataStatus;
    float       _particleLifeTime;
    float       _elapsedTime;
};

