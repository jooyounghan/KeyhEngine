#pragma once
#include "IReflectObjectLoader.h"
#include "RhiEnum.h"

namespace keyh
{
	struct REFLECTIVE(RhiRenderTargetBlendState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRenderTargetBlendState)

		KEYH_REFLECT_PROPERTY(PropertyName = "BlendEnable")
		bool          _blendEnable           = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "LogicOpEnable")
		bool          _logicOpEnable         = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "SrcBlend")
		EBlendFactor  _srcBlend              = EBlendFactor::One;

		KEYH_REFLECT_PROPERTY(PropertyName = "DestBlend")
		EBlendFactor  _destBlend             = EBlendFactor::Zero;

		KEYH_REFLECT_PROPERTY(PropertyName = "BlendOp")
		EBlendOp      _blendOp               = EBlendOp::Add;

		KEYH_REFLECT_PROPERTY(PropertyName = "SrcBlendAlpha")
		EBlendFactor  _srcBlendAlpha         = EBlendFactor::One;

		KEYH_REFLECT_PROPERTY(PropertyName = "DestBlendAlpha")
		EBlendFactor  _destBlendAlpha        = EBlendFactor::Zero;

		KEYH_REFLECT_PROPERTY(PropertyName = "BlendOpAlpha")
		EBlendOp      _blendOpAlpha          = EBlendOp::Add;

		KEYH_REFLECT_PROPERTY(PropertyName = "LogicOp")
		ELogicOp      _logicOp               = ELogicOp::Noop;

		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetWriteMask")
		EColorWriteMask _renderTargetWriteMask = EColorWriteMask::All;
	};

	struct REFLECTIVE(RhiBlendState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiBlendState)

		static constexpr uint32 kMaxRenderTargets = 8;

		KEYH_REFLECT_PROPERTY(PropertyName = "AlphaToCoverageEnable")
		bool _alphaToCoverageEnable  = false;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "IndependentBlendEnable")
		bool _independentBlendEnable = false;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargets")
		Vector<RhiRenderTargetBlendState> _renderTarget;
	};

	using BlendStateMap = HashMap<FlyweightStringA, Ptr<RhiBlendState>>;
	class REFLECTIVE(BlendStateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(BlendStateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "BlendStates")
		BlendStateMap _blendStates;

	public:
		void mergeToBlendStateMap(BlendStateMap& blendStates);
	};

	class RhiBlendStateManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiBlendStateManager(const Vector<StaticStringA>& blendStateDirectories);
		~RhiBlendStateManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiBlendState* getBlendState(const FlyweightStringA& stateName) const;

	private:
		BlendStateMap _blendStates;
	};
}

#include "generated/RhiBlendStateManager.reflect_generated.inl"
