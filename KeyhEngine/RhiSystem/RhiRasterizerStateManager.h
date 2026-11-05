#pragma once
#include "RhiEnum.h"
#include "IReflectObjectLoader.h"

namespace keyh
{
	struct REFLECTIVE(RhiRasterizerState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRasterizerState)

		KEYH_REFLECT_PROPERTY(PropertyName = "Fill")
		EFillMode _fillMode = EFillMode::Solid;

		KEYH_REFLECT_PROPERTY(PropertyName = "Cull")
		ECullMode _cullMode = ECullMode::Back;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "Clockwise")
		bool      _frontCounterClockwise = false;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthBias")
		int32     _depthBias = 0;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "SlopeScaledDepthBias")
		float     _slopeScaledDepthBias = 0.f;
	};

	using RasterizerStateMap = HashMap<FlyweightStringA, Ptr<RhiRasterizerState>>;
	class REFLECTIVE(RasterizerStateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(RasterizerStateRegistry)

		REFLECT_PRIVATE:
			KEYH_REFLECT_PROPERTY(PropertyName = "RasterizerStates")
			RasterizerStateMap _rasterizerStates;

	public:
		void mergeToRasterizerStateMap(RasterizerStateMap& rasterizerStates);
	};

	class RhiRasterizerStateManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiRasterizerStateManager(const Vector<StaticStringA>& rasterizerStateDirectories);
		~RhiRasterizerStateManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiRasterizerState* getRasterizerState(const FlyweightStringA& stateName) const;

	private:
		RasterizerStateMap _rasterizerStates;
	};
}

#include "generated/RhiRasterizerStateManager.reflect_generated.inl"
