#include "RhiSystemPch.h"
#include "RhiRenderTargetStateManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiRenderTargetState);
	KEYH_REFLECT_DEFINE_BODY(RenderTargetStateRegistry);

	void RenderTargetStateRegistry::mergeToRenderTargetStateMap(RenderTargetStateMap& renderTargetStates)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiRenderTargetState>>& bucket : _renderTargetStates)
		{
			const FlyweightStringA& stateName = bucket.key();
			Ptr<RhiRenderTargetState>& renderTargetState = bucket.value();

			RenderTargetStateMap::FindResult findResult = renderTargetStates.find(stateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate render target state name '%s'.", stateName.c_str());
				continue;
			}

			renderTargetStates.insert(stateName, keyh::move(renderTargetState));
		}
	}

	RhiRenderTargetStateManager::RhiRenderTargetStateManager(const Vector<StaticStringA>& renderTargetStateDirectories)
		: IReflectObjectManager(renderTargetStateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<RenderTargetStateRegistry>(
			kRenderTargetStateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}
	void RhiRenderTargetStateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		return static_cast<RenderTargetStateRegistry*>(reflectObject)->mergeToRenderTargetStateMap(_renderTargetStates);
	}

	const RhiRenderTargetState* RhiRenderTargetStateManager::getRenderTargetState(const FlyweightStringA & stateName) const
	{
		RenderTargetStateMap::ConstFindResult findResult = _renderTargetStates.find(stateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Render target state not found[%s]", stateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/RhiRenderTargetStateManager.reflect_generated.cpp.inl"
