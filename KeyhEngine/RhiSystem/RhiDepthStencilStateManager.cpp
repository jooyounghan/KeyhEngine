#include "RhiSystemPch.h"
#include "RhiDepthStencilStateManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiDepthStencilOpState);
	KEYH_REFLECT_DEFINE_BODY(RhiDepthStencilState);
	KEYH_REFLECT_DEFINE_BODY(DepthStencilStateRegistry);

	void DepthStencilStateRegistry::mergeToDepthStencilStateMap(DepthStencilStateMap& depthStencilStates)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiDepthStencilState>>& bucket : _depthStencilStates)
		{
			const FlyweightStringA& stateName = bucket.key();
			Ptr<RhiDepthStencilState>& depthStencilState = bucket.value();

			DepthStencilStateMap::FindResult findResult = depthStencilStates.find(stateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate depthStencil state name '%s'.", stateName.c_str());
				continue;
			}

			depthStencilStates.insert(stateName, keyh::move(depthStencilState));
		}
	}

	RhiDepthStencilStateManager::RhiDepthStencilStateManager(const Vector<StaticStringA>& depthStencilStateDirectories)
		: IReflectObjectManager(depthStencilStateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<DepthStencilStateRegistry>(
			kDepthStencilStateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}
	void RhiDepthStencilStateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		return static_cast<DepthStencilStateRegistry*>(reflectObject)->mergeToDepthStencilStateMap(_depthStencilStates);
	}

	const RhiDepthStencilState* RhiDepthStencilStateManager::getDepthStencilState(const FlyweightStringA & stateName) const
	{

		DepthStencilStateMap::ConstFindResult findResult = _depthStencilStates.find(stateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "DepthStencil State not found[%s]", stateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/RhiDepthStencilStateManager.reflect_generated.cpp.inl"
