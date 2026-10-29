#include "RhiSystemPch.h"
#include "RhiBlendStateManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiRenderTargetBlendState);
	KEYH_REFLECT_DEFINE_BODY(RhiBlendState);
	KEYH_REFLECT_DEFINE_BODY(BlendStateRegistry);

	void BlendStateRegistry::mergeToBlendStateMap(BlendStateMap& blendStates)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiBlendState>>& bucket : _blendStates)
		{
			const FlyweightStringA& stateName = bucket.key();
			Ptr<RhiBlendState>& blendState = bucket.value();

			BlendStateMap::FindResult findResult = blendStates.find(stateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate blend state name '%s'.", stateName.c_str());
				continue;
			}

			blendStates.insert(stateName, keyh::move(blendState));
		}
	}

	RhiBlendStateManager::RhiBlendStateManager(const Vector<StaticStringA>& blendStateDirectories)
		: IReflectObjectManager(blendStateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<BlendStateRegistry>(
			kBlendStateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}
	void RhiBlendStateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		return static_cast<BlendStateRegistry*>(reflectObject)->mergeToBlendStateMap(_blendStates);
	}

	const RhiBlendState* RhiBlendStateManager::getBlendState(const FlyweightStringA & stateName) const
	{

		BlendStateMap::ConstFindResult findResult = _blendStates.find(stateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Blend State not found[%s]", stateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/RhiBlendStateManager.reflect_generated.cpp.inl"
