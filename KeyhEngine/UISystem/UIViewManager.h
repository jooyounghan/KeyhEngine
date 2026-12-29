#pragma once
#include "IReflectObjectImporter.h"

namespace keyh
{
	class UIViewDefinition;
	class UIViewData;
	class UIViewElementDefinition;
	class UIViewElementData;

	class UIViewManager : public IReflectObjectImporter
	{
	public:
		explicit UIViewManager(const Vector<StaticStringA>& uiViewDirectories);
		~UIViewManager() override = default;

	public:
		const UIViewData* getViewData(const FlyweightStringA& viewName) const;
		bool updateLayout(const FlyweightStringA& viewName, float viewportWidth, float viewportHeight);

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;
		HashMap<FlyweightStringA, Ptr<UIViewData>> _viewDatas;

	};
}

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<UIViewDefinition, UIViewData>(const UIViewDefinition& rawData, UIViewData& binaryData);
}
#pragma endregion

