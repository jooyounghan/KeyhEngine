#pragma once
#include "IReflectObjectLoader.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	using PipelineResourceLayoutMap = HashMap<FlyweightStringA, Ptr<RhiPipelineResourceLayout>>;
	class REFLECTIVE(PipelineResourceLayoutRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineResourceLayoutRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineResourceLayouts")
		PipelineResourceLayoutMap _pipelineResourceLayouts;

	public:
		void mergeToPipelineResourceLayoutMap(PipelineResourceLayoutMap& pipelineResourceLayouts);
	};

	class RhiPipelineResourceLayoutManager : public JsonReflectObjectLoader
	{
	public:
		explicit RhiPipelineResourceLayoutManager(const Vector<StaticStringA>& pipelineResourceLayoutDirectories);
		~RhiPipelineResourceLayoutManager() override = default;

	private:
		void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiPipelineResourceLayout* getPipelineResourceLayout(const FlyweightStringA& layoutName) const;

	private:
		PipelineResourceLayoutMap _pipelineResourceLayouts;
	};
}

#include "generated/RhiPipelineResourceLayoutManager.reflect_generated.inl"
