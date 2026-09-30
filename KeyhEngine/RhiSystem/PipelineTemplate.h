#pragma once
#include "RhiEnum.h"

namespace keyh
{
	KEYH_REFLECT_ENUM
	enum class ERhiPipelineType : uint8 { Graphics, Compute, Count };

	struct REFLECTIVE(RhiRasterizerDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRasterizerDesc)
		KEYH_REFLECT_PROPERTY()
		EFillMode _fillMode                     = EFillMode::Solid;
		KEYH_REFLECT_PROPERTY()
		ECullMode _cullMode                     = ECullMode::Back;
		KEYH_REFLECT_PROPERTY()
		bool      _frontCounterClockwise        = false;
		KEYH_REFLECT_PROPERTY()
		int32     _depthBias                    = 0;
		KEYH_REFLECT_PROPERTY()
		float     _slopeScaledDepthBias         = 0.f;
	};

	struct REFLECTIVE(RhiRenderTargetBlendDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRenderTargetBlendDesc)
		KEYH_REFLECT_PROPERTY()
		bool          _blendEnable           = false;
		KEYH_REFLECT_PROPERTY()
		bool          _logicOpEnable         = false;
		KEYH_REFLECT_PROPERTY()
		EBlendFactor  _srcBlend              = EBlendFactor::One;
		KEYH_REFLECT_PROPERTY()
		EBlendFactor  _destBlend             = EBlendFactor::Zero;
		KEYH_REFLECT_PROPERTY()
		EBlendOp      _blendOp               = EBlendOp::Add;
		KEYH_REFLECT_PROPERTY()
		EBlendFactor  _srcBlendAlpha         = EBlendFactor::One;
		KEYH_REFLECT_PROPERTY()
		EBlendFactor  _destBlendAlpha        = EBlendFactor::Zero;
		KEYH_REFLECT_PROPERTY()
		EBlendOp      _blendOpAlpha          = EBlendOp::Add;
		KEYH_REFLECT_PROPERTY()
		ELogicOp      _logicOp               = ELogicOp::Noop;
		KEYH_REFLECT_PROPERTY()
		EColorWriteMask _renderTargetWriteMask = EColorWriteMask::All;
	};

	static constexpr uint32 RhiMaxRenderTargets = 8;

	struct REFLECTIVE(RhiBlendDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiBlendDesc)
		KEYH_REFLECT_PROPERTY()
		bool                   _alphaToCoverageEnable  = false;
		KEYH_REFLECT_PROPERTY()
		bool                   _independentBlendEnable = false;
		KEYH_REFLECT_PROPERTY()
		Vector<RhiRenderTargetBlendDesc> _renderTarget;
	};

	struct REFLECTIVE(RhiDepthStencilOpDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilOpDesc)
		KEYH_REFLECT_PROPERTY()
		EStencilOp         _stencilFailOp      = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY()
		EStencilOp         _stencilDepthFailOp = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY()
		EStencilOp         _stencilPassOp      = EStencilOp::Keep;
		KEYH_REFLECT_PROPERTY()
		EComparisonFunction _stencilFunc       = EComparisonFunction::Always;
	};

	struct REFLECTIVE(RhiDepthStencilDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilDesc)
		KEYH_REFLECT_PROPERTY()
		bool                _depthEnable      = false;
		KEYH_REFLECT_PROPERTY()
		bool                _depthWriteEnable = false;
		KEYH_REFLECT_PROPERTY()
		EComparisonFunction _depthFunc        = EComparisonFunction::LessEqual;
		KEYH_REFLECT_PROPERTY()
		bool                _stencilEnable    = false;
		KEYH_REFLECT_PROPERTY()
		uint8               _stencilReadMask  = 0xFF;
		KEYH_REFLECT_PROPERTY()
		uint8               _stencilWriteMask = 0xFF;
		KEYH_REFLECT_PROPERTY()
		RhiDepthStencilOpDesc _frontFace      = {};
		KEYH_REFLECT_PROPERTY()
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
		KEYH_REFLECT_PROPERTY()
		uint32            _binding          = 0;
		KEYH_REFLECT_PROPERTY()
		uint32            _strideInBytes    = 0;
		KEYH_REFLECT_PROPERTY()
		EVertexInputRate  _inputRate        = EVertexInputRate::PerVertex;
		KEYH_REFLECT_PROPERTY()
		uint32            _instanceStepRate = 1;
	};

	struct REFLECTIVE(RhiInputAttributeDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputAttributeDesc)
		KEYH_REFLECT_PROPERTY()
		uint32          _location       = 0;
		KEYH_REFLECT_PROPERTY()
		uint32          _binding        = 0;
		KEYH_REFLECT_PROPERTY()
		EResourceFormat _format         = EResourceFormat::Unknown;
		KEYH_REFLECT_PROPERTY()
		uint32          _offsetInBytes  = 0;
	};

	struct REFLECTIVE(RhiInputLayoutDesc)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputLayoutDesc)
		KEYH_REFLECT_PROPERTY()
		Vector<RhiInputBindingDesc> _bindings;
		KEYH_REFLECT_PROPERTY()
		Vector<RhiInputAttributeDesc> _attributes;
	};

	class REFLECTIVE(ShaderEntry)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderEntry)

	private:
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

	private:
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderEntry")	
		Vector<ShaderEntry> _shaderEntryList;

	private:
		KEYH_REFLECT_PROPERTY() ERhiPipelineType _type = ERhiPipelineType::Graphics;
		KEYH_REFLECT_PROPERTY() FlyweightStringA _templateName;
		KEYH_REFLECT_PROPERTY() RhiRasterizerDesc _rasterizerDesc;
		KEYH_REFLECT_PROPERTY() RhiBlendDesc _blendDesc;
		KEYH_REFLECT_PROPERTY() RhiDepthStencilDesc _depthStencilDesc;
		KEYH_REFLECT_PROPERTY() RhiInputLayoutDesc _inputLayout;
		KEYH_REFLECT_PROPERTY() EPrimitiveTopologyType _primitiveTopologyType = EPrimitiveTopologyType::Triangle;
		KEYH_REFLECT_PROPERTY() Vector<EResourceFormat> _renderTargetFormats;
		KEYH_REFLECT_PROPERTY() EResourceFormat _depthStencilFormat = EResourceFormat::Unknown;
		KEYH_REFLECT_PROPERTY() uint32 _sampleCount = 1;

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
