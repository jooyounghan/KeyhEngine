#pragma once
#include "IReflectObjectLoader.h"
#include "RhiEnum.h"

namespace keyh
{
	struct REFLECTIVE(RhiRenderTargetState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiRenderTargetState)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetFormats")
		Vector<EResourceFormat> _renderTargetFormats;

		KEYH_REFLECT_PROPERTY(PropertyName = "DepthStencilFormat")
		EResourceFormat _depthStencilFormat = EResourceFormat::Unknown;

		KEYH_REFLECT_PROPERTY(PropertyName = "SampleCount")
		uint32 _sampleCount = 1;

	public:
		inline const Vector<EResourceFormat>& getRenderTargetFormats() const { return _renderTargetFormats; }
		inline EResourceFormat getDepthStencilFormat() const { return _depthStencilFormat; }
		inline uint32 getSampleCount() const { return _sampleCount; }
	};

	using RenderTargetStateMap = HashMap<FlyweightStringA, Ptr<RhiRenderTargetState>>;
	class REFLECTIVE(RenderTargetStateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(RenderTargetStateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "RenderTargetStates")
		RenderTargetStateMap _renderTargetStates;

	public:
		void mergeToRenderTargetStateMap(RenderTargetStateMap& renderTargetStates);
	};

	class RhiRenderTargetStateManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiRenderTargetStateManager(const Vector<StaticStringA>& renderTargetStateDirectories);
		~RhiRenderTargetStateManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiRenderTargetState* getRenderTargetState(const FlyweightStringA& stateName) const;

	private:
		RenderTargetStateMap _renderTargetStates;
	};
}

#include "generated/RhiRenderTargetStateManager.reflect_generated.inl"
