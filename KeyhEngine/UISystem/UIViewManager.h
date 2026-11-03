#pragma once
#include "IReflectObjectManager.h"

namespace keyh
{
	class UIViewManager : public IReflectObjectManager
	{
	public:
		explicit UIViewManager(const Vector<StaticStringA>& uiViewDirectories);
		~UIViewManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	};
}

