#include "RhiSystemPch.h"
#include "RhiInputLayoutStateManager.h"

#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiInputBinding);
	KEYH_REFLECT_DEFINE_BODY(RhiInputAttribute);
	KEYH_REFLECT_DEFINE_BODY(RhiInputLayoutState);
	KEYH_REFLECT_DEFINE_BODY(InputLayoutStateRegistry);

	void InputLayoutStateRegistry::mergeToInputLayoutStateMap(InputLayoutStateMap& inputLayoutStates)
	{
		for (HashBucket<FlyweightStringA, Ptr<RhiInputLayoutState>>& bucket : _inputLayoutStates)
		{
			const FlyweightStringA& stateName = bucket.key();
			Ptr<RhiInputLayoutState>& inputLayoutState = bucket.value();

			InputLayoutStateMap::FindResult findResult = inputLayoutStates.find(stateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate input layout state name '%s'.", stateName.c_str());
				continue;
			}

			inputLayoutStates.insert(stateName, keyh::move(inputLayoutState));
		}
	}

	RhiInputLayoutStateManager::RhiInputLayoutStateManager(const Vector<StaticStringA>& inputLayoutStateDirectories)
		: IReflectObjectManager(inputLayoutStateDirectories, kForcePipeline)
	{
		importReflectObjectFiles<InputLayoutStateRegistry>(
			kInputLayoutStateRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}
	void RhiInputLayoutStateManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		return static_cast<InputLayoutStateRegistry*>(reflectObject)->mergeToInputLayoutStateMap(_inputLayoutStates);
	}

	const RhiInputLayoutState* RhiInputLayoutStateManager::getInputLayoutState(const FlyweightStringA & stateName) const
	{
		InputLayoutStateMap::ConstFindResult findResult = _inputLayoutStates.find(stateName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Input layout state not found[%s]", stateName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/RhiInputLayoutStateManager.reflect_generated.cpp.inl"
