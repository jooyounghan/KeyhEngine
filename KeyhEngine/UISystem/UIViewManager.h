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

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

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

