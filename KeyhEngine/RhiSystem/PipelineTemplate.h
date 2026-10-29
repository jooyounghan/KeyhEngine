#pragma once
#include "RhiEnum.h"
#include "RhiBlendStateManager.h"
#include "RhiDepthStencilStateManager.h"
#include "RhiInputLayoutStateManager.h"

namespace keyh
{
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
		RhiDepthStencilState _depthStencilDesc;
		KEYH_REFLECT_PROPERTY(PropertyName = "InputLayout") 
		RhiInputLayoutState _inputLayout;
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
		const RhiDepthStencilState& getDepthStencilDesc() const { return _depthStencilDesc; }
		const RhiInputLayoutState& getInputLayout() const { return _inputLayout; }
		EPrimitiveTopologyType getPrimitiveTopologyType() const { return _primitiveTopologyType; }
		const Vector<EResourceFormat>& getRenderTargetFormats() const { return _renderTargetFormats; }
		EResourceFormat getDepthStencilFormat() const { return _depthStencilFormat; }
		uint32 getSampleCount() const { return _sampleCount; }
		const Vector<ShaderEntry>& getShaderEntryList() const { return _shaderEntryList; }
	};
}

#include "generated/PipelineTemplate.reflect_generated.inl"
