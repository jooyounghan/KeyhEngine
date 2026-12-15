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
		: JsonReflectObjectLoader(getPipelineDirectories())
		, _rhiDevice(rhiDevice)
		, _materialGroupManager(materialGroupManager)
		, _shaderRegistryManager(shaderRegistryManager)
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "RhiPipelineManager requires an RHI device at construction.");
		KEYH_ASSERT(_materialGroupManager != nullptr, "RhiPipelineManager requires a material group manager at construction.");
		KEYH_ASSERT(_shaderRegistryManager != nullptr, "RhiPipelineManager requires a shader registry manager at construction.");
		const Vector<StaticStringA>& pipelineTemplateDirectories = getPipelineDirectories();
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
			const RhiRasterizerState* rasterizerState = nullptr;
			const RhiBlendState* blendState = nullptr;
			const RhiDepthStencilState* depthStencilState = nullptr;
			const RhiInputLayoutState* inputLayoutState = nullptr;
			const RhiRenderTargetState* renderTargetState = nullptr;
			const RhiPipelineResourceLayout* pipelineResourceLayout = _pipelineResourceLayoutManager->getPipelineResourceLayout(
				pipelineTemplate->getPipelineResourceLayoutName()
			);
			if (pipelineResourceLayout == nullptr)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Pipeline resource layout not found: %s", templateName.c_str());
				continue;
			}

			if (pipelineType == ERhiPipelineType::Graphics)
			{
				rasterizerState = _rasterizerStateManager->getRasterizerState(pipelineTemplate->getRasterizerStateName());
				blendState = _blendStateManager->getBlendState(pipelineTemplate->getBlendStateName());
				depthStencilState = _depthStencilStateManager->getDepthStencilState(pipelineTemplate->getDepthStencilStateName());
				inputLayoutState = _inputLayoutStateManager->getInputLayoutState(pipelineTemplate->getInputLayoutName());
				renderTargetState = _renderTargetStateManager->getRenderTargetState(pipelineTemplate->getRenderTargetStateName());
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
				if (pipelineResourceLayout->validateShaderBindings(*shaderCache) == false)
				{
					KEYH_ASSERT_DEV_ARGS(false, "Shader bindings do not match the resource layout for pipeline '%s', shader ID: %zu", templateName.c_str(), static_cast<size_t>(shaderId));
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

	const Vector<StaticStringA>& RhiPipelineManager::getPipelineDirectories()
	{
		static Vector<StaticStringA> _pipelineDirectories;
		if (_pipelineDirectories.empty())
		{
			CommandLineManager& commandLineManager = CommandLineManager::getInstance();
			const StaticStringA& enginePath = commandLineManager.getCommandLineArgument("EngineResourcePath");

			StaticBufferA<kMaxPathLength> enginePathBuffer;
			enginePathBuffer.format("%s\\Pipeline", enginePath.c_str());
			_pipelineDirectories.push_back(StaticStringA(enginePathBuffer.getBuffer(), enginePathBuffer.size()));
		}

		return _pipelineDirectories;
	}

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
