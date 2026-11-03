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
		KEYH_REFLECT_DECLARE_BODY(UIButtonControlData)

	public:
		virtual void applyProperties(
			const FlyweightStringA & propertyName
			, const StaticStringA & propertyValue
		)
		{

		}
	};
}

#include "generated/UIViewElementDataBuilder.reflect_generated.inl"
