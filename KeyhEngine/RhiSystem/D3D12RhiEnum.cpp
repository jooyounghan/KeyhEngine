#include "RhiSystemPch.h"
#include "D3D12RhiEnum.h"

namespace keyh
{
#pragma region ResourceFormat
	D3D12ResourceFormatInfo::D3D12ResourceFormatInfo(
        const char* name
        , unsigned int bytesPerPixel
        , unsigned int blockSize
        , bool isDepthFormat
        , bool isCompressed
        , DXGI_FORMAT format
        , DXGI_FORMAT srgbFormat
    )
        : ResourceFormatInfoBase{ name, bytesPerPixel, blockSize, isDepthFormat, isCompressed, format, srgbFormat }
    {}

    void D3D12ResourceFormatInfo::initializePlatformTable()
    {
        registerEntry(EResourceFormat::Unknown,				{ "UNKNOWN",			0,  0, false, false, DXGI_FORMAT::DXGI_FORMAT_UNKNOWN,				DXGI_FORMAT::DXGI_FORMAT_UNKNOWN           });
        registerEntry(EResourceFormat::R16G16B16A16_Float,	{ "R16G16B16A16_FLOAT",	8,  1, false, false, DXGI_FORMAT::DXGI_FORMAT_R16G16B16A16_FLOAT,	DXGI_FORMAT::DXGI_FORMAT_R16G16B16A16_FLOAT });
		registerEntry(EResourceFormat::R16G16_Float,			{ "R16G16_FLOAT",		4,	1, false, false, DXGI_FORMAT::DXGI_FORMAT_R16G16_FLOAT,			DXGI_FORMAT::DXGI_FORMAT_R16G16_FLOAT });
        registerEntry(EResourceFormat::R32G32B32A32_Float,	{ "R32G32B32A32_FLOAT",	16, 1, false, false, DXGI_FORMAT::DXGI_FORMAT_R32G32B32A32_FLOAT,	DXGI_FORMAT::DXGI_FORMAT_R32G32B32A32_FLOAT });
		registerEntry(EResourceFormat::R32G32B32_Float,		{ "R32G32B32_FLOAT",	12,	1, false, false, DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT,		DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT });
		registerEntry(EResourceFormat::R32G32_Float,		{ "R32G32_FLOAT",		8,	1, false, false, DXGI_FORMAT::DXGI_FORMAT_R32G32_FLOAT,			DXGI_FORMAT::DXGI_FORMAT_R32G32_FLOAT });
		registerEntry(EResourceFormat::B8G8R8A8_UNorm,		{ "B8G8R8A8_UNORM",		4,  1, false, false, DXGI_FORMAT_B8G8R8A8_UNORM,					DXGI_FORMAT_B8G8R8A8_UNORM_SRGB            });
        registerEntry(EResourceFormat::R8G8B8A8_UNorm,		{ "R8G8B8A8_UNORM",		4,  1, false, false, DXGI_FORMAT_R8G8B8A8_UNORM,					DXGI_FORMAT_R8G8B8A8_UNORM_SRGB            });
        registerEntry(EResourceFormat::R32_Float,			{ "R32_FLOAT",			4,  1, false, false, DXGI_FORMAT_R32_FLOAT,							DXGI_FORMAT_R32_FLOAT                      });
		registerEntry(EResourceFormat::D32_Float,			{ "D32_FLOAT",			4,  1, false, false, DXGI_FORMAT_D32_FLOAT,							DXGI_FORMAT_D32_FLOAT });
		registerEntry(EResourceFormat::BC7_UNorm,			{ "BC7_UNORM",			16, 4, false, true, DXGI_FORMAT_BC7_UNORM,							DXGI_FORMAT_BC7_UNORM_SRGB });
		registerEntry(EResourceFormat::BC7_UNorm_SRGB,		{ "BC7_UNORM_SRGB",		16, 4, false, true, DXGI_FORMAT_BC7_UNORM_SRGB,						DXGI_FORMAT_BC7_UNORM_SRGB });
		registerEntry(EResourceFormat::R8G8B8A8_UNorm_SRGB,	{ "R8G8B8A8_UNORM_SRGB",	4,  1, false, false, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,					DXGI_FORMAT_R8G8B8A8_UNORM_SRGB });
		registerEntry(EResourceFormat::B8G8R8A8_UNorm_SRGB,	{ "B8G8R8A8_UNORM_SRGB",	4,  1, false, false, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,					DXGI_FORMAT_B8G8R8A8_UNORM_SRGB });
		registerEntry(EResourceFormat::BC1_UNorm,			{ "BC1_UNORM",			8,  4, false, true, DXGI_FORMAT_BC1_UNORM,							DXGI_FORMAT_BC1_UNORM_SRGB });
		registerEntry(EResourceFormat::BC1_UNorm_SRGB,		{ "BC1_UNORM_SRGB",		8,  4, false, true, DXGI_FORMAT_BC1_UNORM_SRGB,						DXGI_FORMAT_BC1_UNORM_SRGB });
		registerEntry(EResourceFormat::BC2_UNorm,			{ "BC2_UNORM",			16, 4, false, true, DXGI_FORMAT_BC2_UNORM,							DXGI_FORMAT_BC2_UNORM_SRGB });
		registerEntry(EResourceFormat::BC2_UNorm_SRGB,		{ "BC2_UNORM_SRGB",		16, 4, false, true, DXGI_FORMAT_BC2_UNORM_SRGB,						DXGI_FORMAT_BC2_UNORM_SRGB });
		registerEntry(EResourceFormat::BC3_UNorm,			{ "BC3_UNORM",			16, 4, false, true, DXGI_FORMAT_BC3_UNORM,							DXGI_FORMAT_BC3_UNORM_SRGB });
		registerEntry(EResourceFormat::BC3_UNorm_SRGB,		{ "BC3_UNORM_SRGB",		16, 4, false, true, DXGI_FORMAT_BC3_UNORM_SRGB,						DXGI_FORMAT_BC3_UNORM_SRGB });
		registerEntry(EResourceFormat::BC4_UNorm,			{ "BC4_UNORM",			8,  4, false, true, DXGI_FORMAT_BC4_UNORM,							DXGI_FORMAT_BC4_UNORM });
		registerEntry(EResourceFormat::BC4_SNorm,			{ "BC4_SNORM",			8,  4, false, true, DXGI_FORMAT_BC4_SNORM,							DXGI_FORMAT_BC4_SNORM });
		registerEntry(EResourceFormat::BC5_UNorm,			{ "BC5_UNORM",			16, 4, false, true, DXGI_FORMAT_BC5_UNORM,							DXGI_FORMAT_BC5_UNORM });
		registerEntry(EResourceFormat::BC5_SNorm,			{ "BC5_SNORM",			16, 4, false, true, DXGI_FORMAT_BC5_SNORM,							DXGI_FORMAT_BC5_SNORM });
	}
#pragma endregion

#pragma region CommandQueue
    D3D12CommandQueueInfo::D3D12CommandQueueInfo(
        const char* name
        , bool canPresent
        , D3D12_COMMAND_LIST_TYPE type
    )
        : CommandQueueInfoBase{ name, canPresent, type }
    {
    
    }

    void D3D12CommandQueueInfo::initializePlatformTable()
    {
        registerEntry(ECommandQueueType::Direct,  { "Direct",  true,  D3D12_COMMAND_LIST_TYPE_DIRECT  });
        registerEntry(ECommandQueueType::Compute, { "Compute", false, D3D12_COMMAND_LIST_TYPE_COMPUTE });
        registerEntry(ECommandQueueType::Copy,    { "Copy",    false, D3D12_COMMAND_LIST_TYPE_COPY    });
    }
#pragma endregion

#pragma region HeapType
    D3D12HeapTypeInfo::D3D12HeapTypeInfo(const char* name, D3D12_HEAP_TYPE heapType)
		: HeapTypeInfoBase{ name, heapType }
    {}

    void D3D12HeapTypeInfo::initializePlatformTable()
    {
        registerEntry(EHeapType::Default,  { "Default",  D3D12_HEAP_TYPE_DEFAULT  });
        registerEntry(EHeapType::Upload,   { "Upload",   D3D12_HEAP_TYPE_UPLOAD   });
        registerEntry(EHeapType::Readback, { "Readback", D3D12_HEAP_TYPE_READBACK });
    }
#pragma endregion

#pragma region HeapFlag
	D3D12HeapFlagInfo::D3D12HeapFlagInfo(const char* name, D3D12_HEAP_FLAGS flag)
		: HeapFlagInfoBase{ name, flag }
	{}

	void D3D12HeapFlagInfo::initializePlatformTable()
	{
		registerEntry(EHeapFlag::None            , { "None", D3D12_HEAP_FLAG_NONE });
		registerEntry(EHeapFlag::Shared          , { "Shared", D3D12_HEAP_FLAG_SHARED });
		registerEntry(EHeapFlag::CrossAdapter    , { "CrossAdapter", D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER });
		registerEntry(EHeapFlag::Protected       , { "Protected", D3D12_HEAP_FLAG_HARDWARE_PROTECTED });
		registerEntry(EHeapFlag::NotResident     , { "NotResident", D3D12_HEAP_FLAG_CREATE_NOT_RESIDENT });
	}
#pragma endregion

#pragma region ResourceDimension
    D3D12ResourceDimensionInfo::D3D12ResourceDimensionInfo(const char* name, D3D12_RESOURCE_DIMENSION dimension)
        : ResourceDimensionInfoBase{ name, dimension }
    {}

    void D3D12ResourceDimensionInfo::initializePlatformTable()
    {
        registerEntry(EResourceDimension::Buffer,    { "Buffer",    D3D12_RESOURCE_DIMENSION_BUFFER    });
        registerEntry(EResourceDimension::Texture1D, { "Texture1D", D3D12_RESOURCE_DIMENSION_TEXTURE1D });
        registerEntry(EResourceDimension::Texture2D, { "Texture2D", D3D12_RESOURCE_DIMENSION_TEXTURE2D });
        registerEntry(EResourceDimension::Texture3D, { "Texture3D", D3D12_RESOURCE_DIMENSION_TEXTURE3D });
    }
#pragma endregion


#pragma region ResourceFlag
    D3D12ResourceFlagInfo::D3D12ResourceFlagInfo(const char* name, D3D12_RESOURCE_FLAGS flags)
        : ResourceFlagInfoBase{ name, flags }
    {}

    void D3D12ResourceFlagInfo::initializePlatformTable()
    {
        registerEntry(EResourceFlag::None                   , { "None",               D3D12_RESOURCE_FLAG_NONE });
        registerEntry(EResourceFlag::DenyShaderResource     , { "DenyShaderResource", D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE });
        registerEntry(EResourceFlag::RenderTarget           , { "RenderTarget",       D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET });
        registerEntry(EResourceFlag::DepthStencil           , { "DepthStencil",       D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL });
        registerEntry(EResourceFlag::UnorderedAccess        , { "UnorderedAccess",    D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS });
        registerEntry(EResourceFlag::SimultaneousAccess     , { "SimultaneousAccess", D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS });
        registerEntry(EResourceFlag::CrossAdapter           , { "CrossAdapter",       D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER });
        registerEntry(EResourceFlag::AccelerationStructure  , { "AccelerationStructure", D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE });
    }
#pragma endregion

#pragma region ResourceState
    D3D12ResourceStateInfo::D3D12ResourceStateInfo(const char* name, D3D12_RESOURCE_STATES state)
        : ResourceStateInfoBase{ name, state }
    {}

    void D3D12ResourceStateInfo::initializePlatformTable()
    {
		registerEntry(EResourceStateFlag::Common                            , { "Common", D3D12_RESOURCE_STATE_COMMON });
		registerEntry(EResourceStateFlag::VertexAndConstantBuffer           , { "VertexAndConstantBuffer", D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER });
		registerEntry(EResourceStateFlag::IndexBuffer                       , { "IndexBuffer", D3D12_RESOURCE_STATE_INDEX_BUFFER });
		registerEntry(EResourceStateFlag::RenderTarget                      , { "RenderTarget", D3D12_RESOURCE_STATE_RENDER_TARGET });
		registerEntry(EResourceStateFlag::UnorderedAccess                   , { "UnorderedAccess", D3D12_RESOURCE_STATE_UNORDERED_ACCESS });
		registerEntry(EResourceStateFlag::DepthWrite                        , { "DepthWrite", D3D12_RESOURCE_STATE_DEPTH_WRITE });
		registerEntry(EResourceStateFlag::DepthRead                         , { "DepthRead", D3D12_RESOURCE_STATE_DEPTH_READ });
		registerEntry(EResourceStateFlag::NonPixelShaderResource            , { "NonPixelShaderResource", D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE });
		registerEntry(EResourceStateFlag::PixelShaderResource               , { "PixelShaderResource", D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE });
		registerEntry(EResourceStateFlag::StreamOut                         , { "StreamOut", D3D12_RESOURCE_STATE_STREAM_OUT });
		registerEntry(EResourceStateFlag::IndirectArgument                  , { "IndirectArgument", D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT });
		registerEntry(EResourceStateFlag::CopyDest                          , { "CopyDest", D3D12_RESOURCE_STATE_COPY_DEST });
		registerEntry(EResourceStateFlag::CopySource                        , { "CopySource", D3D12_RESOURCE_STATE_COPY_SOURCE });
		registerEntry(EResourceStateFlag::ResolveDest                       , { "ResolveDest", D3D12_RESOURCE_STATE_RESOLVE_DEST });
		registerEntry(EResourceStateFlag::ResolveSource                     , { "ResolveSource", D3D12_RESOURCE_STATE_RESOLVE_SOURCE });
		registerEntry(EResourceStateFlag::RaytracingAccelerationStructure   , { "RaytracingAccelerationStructure", D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE });
    }
#pragma endregion

#pragma region DescriptorType
    D3D12DescriptorTypeInfo::D3D12DescriptorTypeInfo(const char* name, D3D12_DESCRIPTOR_RANGE_TYPE type)
		: DescriptorTypeInfoBase{ name, type }
    {}

    void D3D12DescriptorTypeInfo::initializePlatformTable()
    {
		registerEntry(EDescriptorType::UniformBuffer             , { "UniformBuffer", D3D12_DESCRIPTOR_RANGE_TYPE_CBV });
		registerEntry(EDescriptorType::StorageBufferReadOnly     , { "StorageBufferReadOnly", D3D12_DESCRIPTOR_RANGE_TYPE_SRV });
		registerEntry(EDescriptorType::StorageBufferReadWrite    , { "StorageBufferReadWrite", D3D12_DESCRIPTOR_RANGE_TYPE_UAV });
		registerEntry(EDescriptorType::SampledImage              , { "SampledImage", D3D12_DESCRIPTOR_RANGE_TYPE_SRV });
		registerEntry(EDescriptorType::StorageImage              , { "StorageImage", D3D12_DESCRIPTOR_RANGE_TYPE_UAV });
		registerEntry(EDescriptorType::Sampler                   , { "Sampler", D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER });
    }
#pragma endregion

#pragma region ShaderStage
    D3D12ShaderStageInfo::D3D12ShaderStageInfo(const char* name, D3D12_SHADER_VISIBILITY visibility)
		: ShaderStageInfoBase{ name, visibility }
    {}

    void D3D12ShaderStageInfo::initializePlatformTable()
    {
        registerEntry(EShaderStage::All             , { "All", D3D12_SHADER_VISIBILITY_ALL } );
		registerEntry(EShaderStage::Vertex          , { "Vertex",  D3D12_SHADER_VISIBILITY_VERTEX });
		registerEntry(EShaderStage::Pixel           , { "Pixel", D3D12_SHADER_VISIBILITY_PIXEL });
		registerEntry(EShaderStage::Hull            , { "Hull", D3D12_SHADER_VISIBILITY_HULL });
		registerEntry(EShaderStage::Domain          , { "Domain", D3D12_SHADER_VISIBILITY_DOMAIN });
		registerEntry(EShaderStage::Geometry        , { "Geometry", D3D12_SHADER_VISIBILITY_GEOMETRY });
        registerEntry(EShaderStage::Amplification   , { "Amplification", D3D12_SHADER_VISIBILITY_AMPLIFICATION });
        registerEntry(EShaderStage::Mesh            , { "Mesh", D3D12_SHADER_VISIBILITY_MESH });
    }
#pragma endregion

#pragma region Filter
    D3D12FilterInfo::D3D12FilterInfo(const char* name, D3D12_FILTER filter)
		: FilterInfoBase{ name, filter }
    {}

	void D3D12FilterInfo::initializePlatformTable()
	{
		registerEntry(EFilterType::MinMagMipPoint   , { "MinMagMipPoint", D3D12_FILTER_MIN_MAG_MIP_POINT });
		registerEntry(EFilterType::MinMagMipLinear  , { "MinMagMipLinear", D3D12_FILTER_MIN_MAG_MIP_LINEAR });
		registerEntry(EFilterType::Anisotropic      , { "Anisotropic", D3D12_FILTER_ANISOTROPIC });
	}
#pragma endregion

#pragma region SamplerAddressMode
    D3D12SamplerAddressModeInfo::D3D12SamplerAddressModeInfo(const char* name, D3D12_TEXTURE_ADDRESS_MODE addressMode)
		: SamplerAddressModeInfoBase{ name, addressMode }
    {}

    void D3D12SamplerAddressModeInfo::initializePlatformTable()
    {
		registerEntry(ESamplerAddressMode::Wrap     , { "Wrap", D3D12_TEXTURE_ADDRESS_MODE_WRAP });
		registerEntry(ESamplerAddressMode::Mirror   , { "Mirror", D3D12_TEXTURE_ADDRESS_MODE_MIRROR });
		registerEntry(ESamplerAddressMode::Clamp    , { "Clamp", D3D12_TEXTURE_ADDRESS_MODE_CLAMP });
		registerEntry(ESamplerAddressMode::Border   , { "Border", D3D12_TEXTURE_ADDRESS_MODE_BORDER });
    }
#pragma endregion

#pragma region ComparisonFunction
	D3D12ComparisonFunctionInfo::D3D12ComparisonFunctionInfo(const char* name, D3D12_COMPARISON_FUNC comparisonFunc)
		: ComparisonFunctionInfoBase{ name, comparisonFunc }
	{}

	void D3D12ComparisonFunctionInfo::initializePlatformTable()
	{
		registerEntry(EComparisonFunction::Never        , { "Never", D3D12_COMPARISON_FUNC_NEVER });
		registerEntry(EComparisonFunction::Less         , { "Less", D3D12_COMPARISON_FUNC_LESS });
		registerEntry(EComparisonFunction::Equal        , { "Equal", D3D12_COMPARISON_FUNC_EQUAL });
		registerEntry(EComparisonFunction::LessEqual    , { "LessEqual", D3D12_COMPARISON_FUNC_LESS_EQUAL });
		registerEntry(EComparisonFunction::Greater      , { "Greater", D3D12_COMPARISON_FUNC_GREATER });
		registerEntry(EComparisonFunction::NotEqual     , { "NotEqual", D3D12_COMPARISON_FUNC_NOT_EQUAL });
		registerEntry(EComparisonFunction::GreaterEqual , { "GreaterEqual", D3D12_COMPARISON_FUNC_GREATER_EQUAL });
		registerEntry(EComparisonFunction::Always       , { "Always", D3D12_COMPARISON_FUNC_ALWAYS });
	}
#pragma endregion

#pragma region FillMode
	D3D12FillModeInfo::D3D12FillModeInfo(const char* name, D3D12_FILL_MODE fillMode)
		: FillModeInfoBase{ name, fillMode }
	{}

	void D3D12FillModeInfo::initializePlatformTable()
	{
		registerEntry(EFillMode::Wireframe, { "Wireframe", D3D12_FILL_MODE_WIREFRAME });
		registerEntry(EFillMode::Solid,     { "Solid",     D3D12_FILL_MODE_SOLID     });
	}
#pragma endregion

#pragma region CullMode
	D3D12CullModeInfo::D3D12CullModeInfo(const char* name, D3D12_CULL_MODE cullMode)
		: CullModeInfoBase{ name, cullMode }
	{}

	void D3D12CullModeInfo::initializePlatformTable()
	{
		registerEntry(ECullMode::None,  { "None",  D3D12_CULL_MODE_NONE  });
		registerEntry(ECullMode::Front, { "Front", D3D12_CULL_MODE_FRONT });
		registerEntry(ECullMode::Back,  { "Back",  D3D12_CULL_MODE_BACK  });
	}
#pragma endregion

#pragma region BlendFactor
	D3D12BlendFactorInfo::D3D12BlendFactorInfo(const char* name, D3D12_BLEND blend)
		: BlendFactorInfoBase{ name, blend }
	{}

	void D3D12BlendFactorInfo::initializePlatformTable()
	{
		registerEntry(EBlendFactor::Zero,          { "Zero",          D3D12_BLEND_ZERO           });
		registerEntry(EBlendFactor::One,           { "One",           D3D12_BLEND_ONE            });
		registerEntry(EBlendFactor::SrcColor,      { "SrcColor",      D3D12_BLEND_SRC_COLOR      });
		registerEntry(EBlendFactor::InvSrcColor,   { "InvSrcColor",   D3D12_BLEND_INV_SRC_COLOR  });
		registerEntry(EBlendFactor::SrcAlpha,      { "SrcAlpha",      D3D12_BLEND_SRC_ALPHA      });
		registerEntry(EBlendFactor::InvSrcAlpha,   { "InvSrcAlpha",   D3D12_BLEND_INV_SRC_ALPHA  });
		registerEntry(EBlendFactor::DstAlpha,      { "DstAlpha",      D3D12_BLEND_DEST_ALPHA     });
		registerEntry(EBlendFactor::InvDstAlpha,   { "InvDstAlpha",   D3D12_BLEND_INV_DEST_ALPHA });
		registerEntry(EBlendFactor::DstColor,      { "DstColor",      D3D12_BLEND_DEST_COLOR     });
		registerEntry(EBlendFactor::InvDstColor,   { "InvDstColor",   D3D12_BLEND_INV_DEST_COLOR });
		registerEntry(EBlendFactor::SrcAlphaSat,      { "SrcAlphaSat",      D3D12_BLEND_SRC_ALPHA_SAT    });
		registerEntry(EBlendFactor::ConstantColor,    { "ConstantColor",    D3D12_BLEND_BLEND_FACTOR     });
		registerEntry(EBlendFactor::InvConstantColor, { "InvConstantColor", D3D12_BLEND_INV_BLEND_FACTOR });
		registerEntry(EBlendFactor::Src1Color,     { "Src1Color",     D3D12_BLEND_SRC1_COLOR     });
		registerEntry(EBlendFactor::InvSrc1Color,  { "InvSrc1Color",  D3D12_BLEND_INV_SRC1_COLOR });
		registerEntry(EBlendFactor::Src1Alpha,     { "Src1Alpha",     D3D12_BLEND_SRC1_ALPHA     });
		registerEntry(EBlendFactor::InvSrc1Alpha,  { "InvSrc1Alpha",  D3D12_BLEND_INV_SRC1_ALPHA });
	}
#pragma endregion

#pragma region BlendOp
	D3D12BlendOpInfo::D3D12BlendOpInfo(const char* name, D3D12_BLEND_OP blendOp)
		: BlendOpInfoBase{ name, blendOp }
	{}

	void D3D12BlendOpInfo::initializePlatformTable()
	{
		registerEntry(EBlendOp::Add,        { "Add",        D3D12_BLEND_OP_ADD          });
		registerEntry(EBlendOp::Subtract,   { "Subtract",   D3D12_BLEND_OP_SUBTRACT     });
		registerEntry(EBlendOp::RevSubtract,{ "RevSubtract",D3D12_BLEND_OP_REV_SUBTRACT });
		registerEntry(EBlendOp::Min,        { "Min",        D3D12_BLEND_OP_MIN          });
		registerEntry(EBlendOp::Max,        { "Max",        D3D12_BLEND_OP_MAX          });
	}
#pragma endregion


#pragma region StencilOp
	D3D12LogicOpInfo::D3D12LogicOpInfo(const char* name, D3D12_LOGIC_OP logicOp)
		: LogicOpInfoBase{ name, logicOp }
	{}

	void D3D12LogicOpInfo::initializePlatformTable()
	{
		registerEntry(ELogicOp::Clear, { "Clear", D3D12_LOGIC_OP_CLEAR });
		registerEntry(ELogicOp::Set, { "Set", D3D12_LOGIC_OP_SET });
		registerEntry(ELogicOp::Copy, { "Copy", D3D12_LOGIC_OP_COPY });
		registerEntry(ELogicOp::CopyInverted, { "CopyInverted", D3D12_LOGIC_OP_COPY_INVERTED });
		registerEntry(ELogicOp::Noop, { "Noop", D3D12_LOGIC_OP_NOOP });
		registerEntry(ELogicOp::Invert, { "Invert", D3D12_LOGIC_OP_INVERT });
		registerEntry(ELogicOp::And, { "And", D3D12_LOGIC_OP_AND });
		registerEntry(ELogicOp::Nand, { "Nand", D3D12_LOGIC_OP_NAND });
		registerEntry(ELogicOp::Or, { "Or", D3D12_LOGIC_OP_OR });
		registerEntry(ELogicOp::Nor, { "Nor", D3D12_LOGIC_OP_NOR });
		registerEntry(ELogicOp::Xor, { "Xor", D3D12_LOGIC_OP_XOR });
		registerEntry(ELogicOp::Equiv, { "Equiv", D3D12_LOGIC_OP_EQUIV });
		registerEntry(ELogicOp::AndReverse, { "AndReverse", D3D12_LOGIC_OP_AND_REVERSE });
		registerEntry(ELogicOp::AndInverted, { "AndInverted", D3D12_LOGIC_OP_AND_INVERTED });
		registerEntry(ELogicOp::OrReverse, { "OrReverse", D3D12_LOGIC_OP_OR_REVERSE });
		registerEntry(ELogicOp::OrInverted, { "OrInverted", D3D12_LOGIC_OP_OR_INVERTED });
	}
#pragma endregion

	D3D12StencilOpInfo::D3D12StencilOpInfo(const char* name, D3D12_STENCIL_OP stencilOp)
		: StencilOpInfoBase{ name, stencilOp }
	{}

	void D3D12StencilOpInfo::initializePlatformTable()
	{
		registerEntry(EStencilOp::Keep,    { "Keep",    D3D12_STENCIL_OP_KEEP     });
		registerEntry(EStencilOp::Zero,    { "Zero",    D3D12_STENCIL_OP_ZERO     });
		registerEntry(EStencilOp::Replace, { "Replace", D3D12_STENCIL_OP_REPLACE  });
		registerEntry(EStencilOp::IncrSat, { "IncrSat", D3D12_STENCIL_OP_INCR_SAT });
		registerEntry(EStencilOp::DecrSat, { "DecrSat", D3D12_STENCIL_OP_DECR_SAT });
		registerEntry(EStencilOp::Invert,  { "Invert",  D3D12_STENCIL_OP_INVERT   });
		registerEntry(EStencilOp::Incr,    { "Incr",    D3D12_STENCIL_OP_INCR     });
		registerEntry(EStencilOp::Decr,    { "Decr",    D3D12_STENCIL_OP_DECR     });
	}
#pragma endregion

#pragma region PrimitiveTopologyType
	D3D12PrimitiveTopologyTypeInfo::D3D12PrimitiveTopologyTypeInfo(const char* name, D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType, D3D_PRIMITIVE_TOPOLOGY topology)
		: PrimitiveTopologyTypeInfoBase{ name, topologyType, topology }
	{}

	void D3D12PrimitiveTopologyTypeInfo::initializePlatformTable()
	{
		registerEntry(EPrimitiveTopologyType::Undefined, { "Undefined", D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED, D3D_PRIMITIVE_TOPOLOGY_UNDEFINED    });
		registerEntry(EPrimitiveTopologyType::Point,     { "Point",     D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT,     D3D_PRIMITIVE_TOPOLOGY_POINTLIST     });
		registerEntry(EPrimitiveTopologyType::Line,      { "Line",      D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE,      D3D_PRIMITIVE_TOPOLOGY_LINELIST      });
		registerEntry(EPrimitiveTopologyType::Triangle,  { "Triangle",  D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,  D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST  });
	}
#pragma endregion

#pragma region ResourceBarrierType
	D3D12ResourceBarrierTypeInfo::D3D12ResourceBarrierTypeInfo(const char* name, D3D12_RESOURCE_BARRIER_TYPE barrierType)
		: ResourceBarrierTypeInfoBase{ name, barrierType }
	{}

	void D3D12ResourceBarrierTypeInfo::initializePlatformTable()
	{
		registerEntry(EResourceBarrierType::Transition,      { "Transition",      D3D12_RESOURCE_BARRIER_TYPE_TRANSITION   });
		registerEntry(EResourceBarrierType::Aliasing,        { "Aliasing",        D3D12_RESOURCE_BARRIER_TYPE_ALIASING     });
		registerEntry(EResourceBarrierType::UnorderedAccess, { "UnorderedAccess", D3D12_RESOURCE_BARRIER_TYPE_UAV          });
	}
#pragma endregion
}
