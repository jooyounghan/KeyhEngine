#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct REFLECTIVE(RhiRasterizerDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRasterizerDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "FillMode")
		EFillMode _fillMode                     = EFillMode::Solid;
		KEYH_REFLECT_PROPERTY(PropertyName = "CullMode")
		ECullMode _cullMode                     = ECullMode::Back;
		KEYH_REFLECT_PROPERTY(PropertyName = "FrontCounterClockwise")
		bool      _frontCounterClockwise        = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthBias")
		int32     _depthBias                    = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "SlopeScaledDepthBias")
		float     _slopeScaledDepthBias         = 0.f;
	};

	struct REFLECTIVE(RhiRenderTargetBlendDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRenderTargetBlendDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "BlendEnable")
		bool          _blendEnable           = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "LogicOpEnable")
		bool          _logicOpEnable         = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "SrcBlend")
		EBlendFactor  _srcBlend              = EBlendFactor::One;
		KEYH_REFLECT_PROPERTY(PropertyName = "DestBlend")
		EBlendFactor  _destBlend             = EBlendFactor::Zero;
		KEYH_REFLECT_PROPERTY(PropertyName = "BlendOp")
		EBlendOp      _blendOp               = EBlendOp::Add;
		KEYH_REFLECT_PROPERTY(PropertyName = "SrcBlendAlpha")
		EBlendFactor  _srcBlendAlpha         = EBlendFactor::One;
		KEYH_REFLECT_PROPERTY(PropertyName = "DestBlendAlpha")
		EBlendFactor  _destBlendAlpha        = EBlendFactor::Zero;
		KEYH_REFLECT_PROPERTY(PropertyName = "BlendOpAlpha")
		EBlendOp      _blendOpAlpha          = EBlendOp::Add;
		KEYH_REFLECT_PROPERTY(PropertyName = "LogicOp")
		ELogicOp      _logicOp               = ELogicOp::Noop;
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetWriteMask")
		EColorWriteMask _renderTargetWriteMask = EColorWriteMask::All;
	};

	static constexpr uint32 RhiMaxRenderTargets = 8;

	struct REFLECTIVE(RhiBlendDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiBlendDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "AlphaToCoverageEnable")
		bool _alphaToCoverageEnable  = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "IndependentBlendEnable")
		bool _independentBlendEnable = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargets")
		Vector<RhiRenderTargetBlendDesc> _renderTarget;
	};

	struct REFLECTIVE(RhiDepthStencilOpDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilOpDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilFailOp")
		EStencilOp         _stencilFailOp      = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilDepthFailOp")
		EStencilOp         _stencilDepthFailOp = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilPassOp")
		EStencilOp         _stencilPassOp      = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilFunc")
		EComparisonFunction _stencilFunc       = EComparisonFunction::Always;
	};

	struct REFLECTIVE(RhiDepthStencilDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthEnable")
		bool                _depthEnable      = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthWriteEnable")
		bool                _depthWriteEnable = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthFunc")
		EComparisonFunction _depthFunc        = EComparisonFunction::LessEqual;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilEnable")
		bool                _stencilEnable    = false;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilReadMask")
		uint8               _stencilReadMask  = 0xFF;
		KEYH_REFLECT_PROPERTY(PropertyName = "StencilWriteMask")
		uint8               _stencilWriteMask = 0xFF;
		KEYH_REFLECT_PROPERTY(PropertyName = "FrontFace")
		RhiDepthStencilOpDesc _frontFace      = {};
		KEYH_REFLECT_PROPERTY(PropertyName = "BackFace")
		RhiDepthStencilOpDesc _backFace       = {};
	};

	KEYH_REFLECT_ENUM
	enum class EVertexInputRate : uint8
	{
		PerVertex,
		PerInstance,
		Count
	};

	struct REFLECTIVE(RhiInputBindingDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputBindingDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "Binding")
		uint32            _binding          = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "StrideInBytes")
		uint32            _strideInBytes    = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "InputRate")
		EVertexInputRate  _inputRate        = EVertexInputRate::PerVertex;
		KEYH_REFLECT_PROPERTY(PropertyName = "InstanceStepRate")
		uint32            _instanceStepRate = 1;
	};

	struct REFLECTIVE(RhiInputAttributeDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputAttributeDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "SemanticName")
		FlyweightStringA _semanticName = FlyweightStringA::Empty;
		KEYH_REFLECT_PROPERTY(PropertyName = "SemanticIndex")
		uint32          _semanticIndex  = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Location")
		uint32          _location       = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Binding")
		uint32          _binding        = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Format")
		EResourceFormat _format         = EResourceFormat::Unknown;
		KEYH_REFLECT_PROPERTY(PropertyName = "OffsetInBytes")
		uint32          _offsetInBytes  = 0;
	};

	struct REFLECTIVE(RhiInputLayoutDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputLayoutDesc)
		KEYH_REFLECT_PROPERTY(PropertyName = "Bindings")
		Vector<RhiInputBindingDesc> _bindings;
		KEYH_REFLECT_PROPERTY(PropertyName = "Attributes")
		Vector<RhiInputAttributeDesc> _attributes;
	};

	class REFLECTIVE(ShaderEntry)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderEntry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Stage")
		EShaderStage _stage = EShaderStage::Vertex;
		KEYH_REFLECT_PROPERTY(PropertyName = "EntryName")
		StaticStringW _entryName;
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderCompileVersion")
		StaticStringW _shaderCompileVersion;

	public:
		inline EShaderStage getStage() const { return _stage; }
		inline const StaticStringW& getEntryName() const { return _entryName; }
		inline const StaticStringW& getShaderCompileVersion() const { return _shaderCompileVersion; }
	};

	class REFLECTIVE(PipelineTemplate)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplate)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderEntry")	
		Vector<ShaderEntry> _shaderEntryList;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Type") 
		ERhiPipelineType _type = ERhiPipelineType::Graphics;
		KEYH_REFLECT_PROPERTY(PropertyName = "TemplateName")
		FlyweightStringA _templateName;
		KEYH_REFLECT_PROPERTY(PropertyName = "RasterizerDesc") 
		RhiRasterizerDesc _rasterizerDesc;
		KEYH_REFLECT_PROPERTY(PropertyName = "BlendDesc") 
		RhiBlendDesc _blendDesc;
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilDesc") 
		RhiDepthStencilDesc _depthStencilDesc;
		KEYH_REFLECT_PROPERTY(PropertyName = "InputLayout") 
		RhiInputLayoutDesc _inputLayout;
		KEYH_REFLECT_PROPERTY(PropertyName = "PrimitiveTopologyType") 
		EPrimitiveTopologyType _primitiveTopologyType = EPrimitiveTopologyType::Triangle;
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetFormats") 
		Vector<EResourceFormat> _renderTargetFormats;
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilFormat") 
		EResourceFormat _depthStencilFormat = EResourceFormat::Unknown;
		KEYH_REFLECT_PROPERTY(PropertyName = "SampleCount") 
		uint32 _sampleCount = 1;

	public:
		ERhiPipelineType getType() const { return _type; }
		const FlyweightStringA& getTemplateName() const { return _templateName; }
		const RhiRasterizerDesc& getRasterizerDesc() const { return _rasterizerDesc; }
		const RhiBlendDesc& getBlendDesc() const { return _blendDesc; }
		const RhiDepthStencilDesc& getDepthStencilDesc() const { return _depthStencilDesc; }
		const RhiInputLayoutDesc& getInputLayout() const { return _inputLayout; }
		EPrimitiveTopologyType getPrimitiveTopologyType() const { return _primitiveTopologyType; }
		const Vector<EResourceFormat>& getRenderTargetFormats() const { return _renderTargetFormats; }
		EResourceFormat getDepthStencilFormat() const { return _depthStencilFormat; }
		uint32 getSampleCount() const { return _sampleCount; }
		const Vector<ShaderEntry>& getShaderEntryList() const { return _shaderEntryList; }
	};
}

#include "generated/PipelineTemplate.reflect_generated.inl"
