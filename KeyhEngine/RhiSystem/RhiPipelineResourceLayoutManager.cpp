#include "RhiSystemPch.h"
#include "RhiPipelineResourceLayoutManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(PipelineResourceLayoutRegistry);

	void PipelineResourceLayoutRegistry::mergeToPipelineResourceLayoutMap(PipelineResourceLayoutMap& pipelineResourceLayouts)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiPipelineResourceLayout>>& bucket : _pipelineResourceLayouts)
		{
			const FlyweightStringA& layoutName = bucket.key();
			Ptr<RhiPipelineResourceLayout>& pipelineResourceLayout = bucket.value();
			if (pipelineResourceLayout.get() == nullptr || pipelineResourceLayout->validate() == false)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Invalid pipeline resource layout: %s", layoutName.c_str());
				continue;
			}

			PipelineResourceLayoutMap::FindResult findResult = pipelineResourceLayouts.find(layoutName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate pipeline resource layout name '%s'.", layoutName.c_str());
				continue;
			}

			pipelineResourceLayouts.insert(layoutName, keyh::move(pipelineResourceLayout));
		}
		_pipelineResourceLayouts.clear();
	}

	RhiPipelineResourceLayoutManager::RhiPipelineResourceLayoutManager(const Vector<StaticStringA>& pipelineResourceLayoutDirectories)
		: JsonReflectObjectLoader(pipelineResourceLayoutDirectories)
	{
		importReflectObjectFiles<PipelineResourceLayoutRegistry>(
			kPipelineResourceLayoutRegistryFileName
			, kJsonExtension
		);
	}

	void RhiPipelineResourceLayoutManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		static_cast<PipelineResourceLayoutRegistry*>(reflectObject)->mergeToPipelineResourceLayoutMap(_pipelineResourceLayouts);
	}

	const RhiPipelineResourceLayout* RhiPipelineResourceLayoutManager::getPipelineResourceLayout(const FlyweightStringA& layoutName) const
	{
		PipelineResourceLayoutMap::ConstFindResult findResult = _pipelineResourceLayouts.find(layoutName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Pipeline resource layout not found[%s]", layoutName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}

#include "generated/RhiPipelineResourceLayoutManager.reflect_generated.cpp.inl"
