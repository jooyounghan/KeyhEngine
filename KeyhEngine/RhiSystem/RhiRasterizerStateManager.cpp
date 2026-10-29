#include "RhiSystemPch.h"
#include "RhiRasterizerStateManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiRasterizerState);
	KEYH_REFLECT_DEFINE_BODY(RasterizerStateRegistry);

	void RasterizerStateRegistry::mergeToRasterizerStateMap(RasterizerStateMap& rasterizerStates)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiRasterizerState>>& bucket : _rasterizerStates)
		{
			const FlyweightStringA& stateName = bucket.key();
			Ptr<RhiRasterizerState>& rasterizerState = bucket.value();

			RasterizerStateMap::FindResult findResult = rasterizerStates.find(stateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate rasterizer state name '%s'.", stateName.c_str());
				continue;
			}

			rasterizerStates.insert(stateName, keyh::move(rasterizerState));
		}
	}

	RhiRasterizerStateManager::RhiRasterizerStateManager(const Vector<StaticStringA>& rasterizerStateDirectories)
		: IReflectObjectManager(rasterizerStateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<RasterizerStateRegistry>(
			kRasterizerStateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}
	void RhiRasterizerStateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		return static_cast<RasterizerStateRegistry*>(reflectObject)->mergeToRasterizerStateMap(_rasterizerStates);
	}

	const RhiRasterizerState* RhiRasterizerStateManager::getRasterizerState(const FlyweightStringA & stateName) const
	{

		RasterizerStateMap::ConstFindResult findResult = _rasterizerStates.find(stateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Rasterizer State not found[%s]", stateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/RhiRasterizerStateManager.reflect_generated.cpp.inl"
