#include "RhiSystemPch.h"
#include "PipelineTemplateManager.h"
#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(PipelineTemplate)
	KEYH_REFLECT_DEFINE_BODY(PipelineTemplateRegistry);

	void PipelineTemplateRegistry::mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates)
	{
		otherPipelineTemplates.mergeToPipelineTemplateMap(_pipelineTemplates);
	}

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

	PipelineTemplateManager::PipelineTemplateManager(const Vector<StaticStringA>& pipelineTemplateDirectories)
		: IReflectObjectManager(pipelineTemplateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<PipelineTemplateRegistry>(
			kPipelineTemplateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}

	void PipelineTemplateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		static_cast<PipelineTemplateRegistry*>(reflectObject)->mergeToPipelineTemplateMap(_pipelineTemplates);
	}

	const PipelineTemplate* PipelineTemplateManager::getPipelineTemplate(const FlyweightStringA& templateName) const
	{
		PipelineTemplateMap::ConstFindResult findResult = _pipelineTemplates.find(templateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Pipeline template not found[%s]", templateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/PipelineTemplateManager.reflect_generated.cpp.inl"
