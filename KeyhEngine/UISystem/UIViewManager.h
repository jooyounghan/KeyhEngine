#pragma once
#include "IReflectObjectLoader.h"

namespace keyh
{
	class UIViewDefinition;
	class UIViewData;
	class UIViewElementDefinition;
	class UIViewElementData;

	class UIViewManager : public JsonReflectObjectLoader
	{
	public:
		explicit UIViewManager(const Vector<StaticStringA>& uiViewDirectories);
		~UIViewManager() override = default;

	public:
		const UIViewData* getViewData(const FlyweightStringA& viewName) const;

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

	template<>
	void RuntimeBuilder::build<UIViewElementDefinition, UIViewElementData>(const UIViewElementDefinition& rawData, UIViewElementData& binaryData);
}
#pragma endregion

