#pragma once
#include "RhiEnum.h"
#include "IReflectObjectManager.h"

namespace keyh
{
	class REFLECTIVE(PipelineTemplate)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplate)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _templateName;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Type") 
		ERhiPipelineType _type = ERhiPipelineType::Graphics;

		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderRegistry")	
		FlyweightStringA _shaderRegistryName;

		KEYH_REFLECT_PROPERTY(PropertyName = "RasterizerState") 
		FlyweightStringA _rasterizerStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetState")
		FlyweightStringA _renderTargetStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "BlendState")
		FlyweightStringA _blendStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilState")
		FlyweightStringA _depthStencilStateName;

		KEYH_REFLECT_PROPERTY(PropertyName = "InputLayout")
		FlyweightStringA _inputLayoutName;

		KEYH_REFLECT_PROPERTY(PropertyName = "Topology")
		EPrimitiveTopologyType _primitiveTopologyType;

	public:
		inline ERhiPipelineType getType() const { return _type; }
		inline const FlyweightStringA& getTemplateName() const { return _templateName; }
		inline const FlyweightStringA& getShaderRegistryName() const { return _shaderRegistryName; }
		inline const FlyweightStringA& getRasterizerStateName() const { return _rasterizerStateName; }
		inline const FlyweightStringA& getRenderTargetStateName() const { return _renderTargetStateName; }
		inline const FlyweightStringA& getBlendStateName() const { return _blendStateName; }
		inline const FlyweightStringA& getDepthStencilStateName() const { return _depthStencilStateName; }
		inline const FlyweightStringA& getInputLayoutName() const { return _inputLayoutName; }
		inline EPrimitiveTopologyType getPrimitiveTopologyType() const { return _primitiveTopologyType; }
	};
	using PipelineTemplateMap = HashMap<FlyweightStringA, Ptr<PipelineTemplate>>;
	class REFLECTIVE(PipelineTemplateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineTemplates")
		PipelineTemplateMap _pipelineTemplates;

	public:
		const PipelineTemplateMap& getPipelineTemplates() const { return _pipelineTemplates; }
		void mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates);
		void mergeToPipelineTemplateMap(PipelineTemplateMap& pipelineTemplates);
	};

	class PipelineTemplateManager : public IReflectObjectManager
	{
	public:
		explicit PipelineTemplateManager(const Vector<StaticStringA>& pipelineTemplateDirectories);
		~PipelineTemplateManager() override = default;

	private:
		void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const PipelineTemplate* getPipelineTemplate(const FlyweightStringA& templateName) const;

	private:
		PipelineTemplateMap _pipelineTemplates;
	};
}

#include "generated/PipelineTemplateManager.reflect_generated.inl"
