#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"
#include "ShaderBuildConstants.h"

#include "IRhiDevice.h"

#include "MaterialGroupManager.h"
#include "ShaderRegistryManager.h"

#include "RhiRasterizerStateManager.h"
#include "RhiBlendStateManager.h"
#include "RhiDepthStencilStateManager.h"
#include "RhiInputLayoutStateManager.h"
#include "RhiRenderTargetStateManager.h"
#include "RhiPipelineResourceLayoutManager.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(PipelineTemplateRegistry);

	void PipelineTemplateRegistry::mergeToPipelineTemplateMap(PipelineTemplateMap& pipelineTemplates)
	{
		for (HashBucket<FlyweightStringA, Ptr<PipelineTemplate>>& bucket : _pipelineTemplates)
		{
			const FlyweightStringA& templateName = bucket.key();
			Ptr<PipelineTemplate>& pipelineTemplate = bucket.value();

			PipelineTemplateMap::FindResult findResult = pipelineTemplates.find(templateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate pipeline template found: %s", templateName.c_str());
				continue;
			}

			pipelineTemplates.insert(templateName, keyh::move(pipelineTemplate));
		}
		_pipelineTemplates.clear();
	}

	RhiPipelineManager::RhiPipelineManager(
		IRhiDevice* rhiDevice
		, const MaterialGroupManager* materialGroupManager
		, const ShaderRegistryManager* shaderRegistryManager
	)
		: JsonReflectObjectLoader(ShaderRegistryManager::getShaderDirectories())
		, _rhiDevice(rhiDevice)
		, _materialGroupManager(materialGroupManager)
		, _shaderRegistryManager(shaderRegistryManager)
	{
		if (_rhiDevice == nullptr)
		{
			KEYH_ASSERT(false, "An RHI device is required before creating pipelines.");
			return;
		}
		const Vector<StaticStringA>& pipelineTemplateDirectories = ShaderRegistryManager::getShaderDirectories();
		_rasterizerStateManager = makePtr<RhiRasterizerStateManager>(pipelineTemplateDirectories);
		_blendStateManager = makePtr<RhiBlendStateManager>(pipelineTemplateDirectories);
		_depthStencilStateManager = makePtr<RhiDepthStencilStateManager>(pipelineTemplateDirectories);
		_inputLayoutStateManager = makePtr<RhiInputLayoutStateManager>(pipelineTemplateDirectories);
		_renderTargetStateManager = makePtr<RhiRenderTargetStateManager>(pipelineTemplateDirectories);
		_pipelineResourceLayoutManager = makePtr<RhiPipelineResourceLayoutManager>(pipelineTemplateDirectories);

		importReflectObjectFiles<PipelineTemplateRegistry>(
			kPipelineTemplateRegistryFileName
			, kJsonExtension
		);

		for (const HashBucket<FlyweightStringA, Ptr<PipelineTemplate>>& bucket : _pipelineTemplates)
		{
			const FlyweightStringA& templateName = bucket.key();
			const Ptr<PipelineTemplate>& pipelineTemplate = bucket.value();

			if (pipelineTemplate.get() == nullptr)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Invalid pipeline template: %s", templateName.c_str());
				continue;
			}
			
			ERhiPipelineType pipelineType = pipelineTemplate->getType();
			const RhiRasterizerState* rasterizerState = _rasterizerStateManager->getRasterizerState(pipelineTemplate->getRasterizerStateName());
			const RhiBlendState* blendState = _blendStateManager->getBlendState(pipelineTemplate->getBlendStateName());
			const RhiDepthStencilState* depthStencilState = _depthStencilStateManager->getDepthStencilState(pipelineTemplate->getDepthStencilStateName());
			const RhiInputLayoutState* inputLayoutState = _inputLayoutStateManager->getInputLayoutState(pipelineTemplate->getInputLayoutName());
			const RhiRenderTargetState* renderTargetState = _renderTargetStateManager->getRenderTargetState(pipelineTemplate->getRenderTargetStateName());
			const RhiPipelineResourceLayout* pipelineResourceLayout = _pipelineResourceLayoutManager->getPipelineResourceLayout(
				pipelineTemplate->getPipelineResourceLayoutName()
			);

			if (pipelineType == ERhiPipelineType::Graphics)
			{
				if (rasterizerState == nullptr
					|| blendState == nullptr
					|| depthStencilState == nullptr
					|| inputLayoutState == nullptr
					|| renderTargetState == nullptr
				)
				{
					KEYH_ASSERT_DEV_ARGS(false, "Failed to create pipeline template: %s", templateName.c_str());
					continue;
				}
			}

			const FlyweightStringA& shaderRegistryName = pipelineTemplate->getShaderRegistryName();
			Vector<ShaderID> shaderIds;

			const Vector<FlyweightStringA>& materialNames = _materialGroupManager->getMaterialNames(shaderRegistryName);
			if (materialNames.empty())
			{
				shaderIds.push_back(ShaderTag::getShaderID(shaderRegistryName));
			}
			else
			{
				for (const FlyweightStringA& materialName : materialNames)
				{
					shaderIds.push_back(ShaderTag::getShaderID(shaderRegistryName, materialName));
				}
			}

			for (const ShaderID& shaderId : shaderIds)
			{
				const ShaderCache* shaderCache = _shaderRegistryManager->getShaderCache(shaderId);

				if (shaderCache == nullptr)
				{
					KEYH_ASSERT_DEV_ARGS(false, "Failed to create pipeline object for shader ID: %zu", static_cast<size_t>(shaderId));
					continue;
				}

				Ptr<IRhiPipelineObject> pipelineObject;
				if (pipelineType == ERhiPipelineType::Graphics)
				{
					pipelineObject = _rhiDevice->createGraphicsPipeline(
						*pipelineTemplate.get()
						, *shaderCache
						, *pipelineResourceLayout
						, *rasterizerState
						, *blendState
						, *depthStencilState
						, *inputLayoutState
						, *renderTargetState
					);
				}
				else if (pipelineType == ERhiPipelineType::Compute)
				{
					pipelineObject = _rhiDevice->createComputePipeline(
						*pipelineTemplate.get()
						, *shaderCache
						, *pipelineResourceLayout
					);
				}
				else
				{
					KEYH_ASSERT_DEV_ARGS(false, "Unsupported pipeline type: %u", static_cast<uint32>(pipelineType));
					continue;
				}
				_pipelineObjects.insert(shaderId, keyh::move(pipelineObject));
			}			
		}
	}

	RhiPipelineManager::~RhiPipelineManager()
	{}

	void RhiPipelineManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		static_cast<PipelineTemplateRegistry*>(reflectObject)->mergeToPipelineTemplateMap(_pipelineTemplates);
	}

	const IRhiPipelineObject* RhiPipelineManager::getPipelineObject(ShaderID shaderId) const
	{
		PipelineObjectMap::ConstFindResult findResult = _pipelineObjects.find(shaderId);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Pipeline object not found for shader ID: %zu", static_cast<size_t>(shaderId));
			return nullptr;
		}

		return findResult.value()->get();
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
