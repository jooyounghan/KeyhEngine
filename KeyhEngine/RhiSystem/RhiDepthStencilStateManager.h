#pragma once
#include "IReflectObjectLoader.h"
#include "RhiEnum.h"

namespace keyh
{
	struct REFLECTIVE(RhiDepthStencilOpState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilOpState)

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilFailOp")
		EStencilOp         _stencilFailOp      = EStencilOp::Keep;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilDepthFailOp")
		EStencilOp         _stencilDepthFailOp = EStencilOp::Keep;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilPassOp")
		EStencilOp         _stencilPassOp      = EStencilOp::Keep;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilFunc")
		EComparisonFunction _stencilFunc       = EComparisonFunction::Always;
	};

	struct REFLECTIVE(RhiDepthStencilState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiDepthStencilState)

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthEnable")
		bool                _depthEnable      = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthWriteEnable")
		bool                _depthWriteEnable = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthFunc")
		EComparisonFunction _depthFunc        = EComparisonFunction::LessEqual;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilEnable")
		bool                _stencilEnable    = false;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilReadMask")
		uint8               _stencilReadMask  = 0xFF;

		KEYH_REFLECT_PROPERTY(PropertyName = "StencilWriteMask")
		uint8               _stencilWriteMask = 0xFF;

		KEYH_REFLECT_PROPERTY(PropertyName = "FrontFace")
		RhiDepthStencilOpState _frontFace      = {};

		KEYH_REFLECT_PROPERTY(PropertyName = "BackFace")
		RhiDepthStencilOpState _backFace       = {};
	};

	using DepthStencilStateMap = HashMap<FlyweightStringA, Ptr<RhiDepthStencilState>>;
	class REFLECTIVE(DepthStencilStateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(DepthStencilStateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilStates")
		DepthStencilStateMap _depthStencilStates;

	public:
		void mergeToDepthStencilStateMap(DepthStencilStateMap& depthStencilStates);
	};

	class RhiDepthStencilStateManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiDepthStencilStateManager(const Vector<StaticStringA>& depthStencilStateDirectories);
		~RhiDepthStencilStateManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiDepthStencilState* getDepthStencilState(const FlyweightStringA& stateName) const;

	private:
		DepthStencilStateMap _depthStencilStates;
	};
}

#include "generated/RhiDepthStencilStateManager.reflect_generated.inl"
