#pragma once
#include "UIViewData.h"

namespace keyh
{
	class UIViewElementData;

	struct UIViewElementDataBuilder
	{
		static Ptr<UIViewElementData> build(
			const FlyweightStringA& typeName
			, const HashMap<FlyweightStringA, StaticStringA>& properties
		);
		static bool isSupportedType(const FlyweightStringA& typeName);

	private:
		using Creator = Ptr<UIViewElementData>(*)();
		using CreatorMap = HashMap<FlyweightStringA, Creator>;
		static const CreatorMap& getCreators();

	private:
		static Ptr<UIViewElementData> createButtonViewElementData();
		static Ptr<UIViewElementData> createLabelViewElementData();

	};

	class REFLECTIVE_DERIVED(UIButtonControlData, UIViewElementData)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(UIButtonControlData)

	public:
		virtual void applyProperties(
			const FlyweightStringA & propertyName
			, const StaticStringA & propertyValue
		)
		{
			UIViewElementData::applyProperties(propertyName, propertyValue);
		}
	};
}

#include "generated/UIViewElementDataBuilder.reflect_generated.inl"
