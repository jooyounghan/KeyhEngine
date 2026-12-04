#pragma once
#include "RhiEnum.h"
#include "ShaderCommon.h"
#include "PipelineTemplate.h"
#include "IReflectObjectLoader.h"

namespace keyh
{
	class IRhiDevice;
	class MaterialGroupManager;
	class ShaderRegistryManager;
	class RhiRasterizerStateManager;
	class RhiBlendStateManager;
	class RhiDepthStencilStateManager;
	class RhiInputLayoutStateManager;
	class RhiRenderTargetStateManager;
	class RhiPipelineResourceLayoutManager;

	using PipelineTemplateMap = HashMap<FlyweightStringA, Ptr<PipelineTemplate>>;
	class REFLECTIVE(PipelineTemplateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineTemplates")
		PipelineTemplateMap _pipelineTemplates;

	public:
		void mergeToPipelineTemplateMap(PipelineTemplateMap& pipelineTemplates);
	};

	using PipelineObjectMap = HashMap<ShaderID, Ptr<IRhiPipelineObject>>;
	class RhiPipelineManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiPipelineManager(
			IRhiDevice* rhiDevice
			, const MaterialGroupManager* materialGroupManager
			, const ShaderRegistryManager* shaderRegistryManager
		);
		~RhiPipelineManager() override;

	public:
		static const Vector<StaticStringA>& getPipelineDirectories();

	private:
		void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	private:
		Ptr<RhiRasterizerStateManager>		_rasterizerStateManager;
		Ptr<RhiBlendStateManager>			_blendStateManager;
		Ptr<RhiDepthStencilStateManager>	_depthStencilStateManager;
		Ptr<RhiInputLayoutStateManager>		_inputLayoutStateManager;
		Ptr<RhiRenderTargetStateManager>	_renderTargetStateManager;
		Ptr<RhiPipelineResourceLayoutManager> _pipelineResourceLayoutManager;

	private:
		PipelineTemplateMap _pipelineTemplates;
		PipelineObjectMap	_pipelineObjects;

	public:
		const IRhiPipelineObject* getPipelineObject(ShaderID shaderId) const;

	private:
		IRhiDevice*							_rhiDevice = nullptr;
		const ShaderRegistryManager*		_shaderRegistryManager = nullptr;
		const MaterialGroupManager*			_materialGroupManager = nullptr;
	};
}

#include "generated/RhiPipelineManager.reflect_generated.inl"
