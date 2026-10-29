#pragma once
#include "IReflectObjectManager.h"

namespace keyh
{
	class MaterialDefinition;
	class MaterialLayout;
	
	using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;
	class MaterialLayoutManager : public IReflectObjectManager
	{
	public:
		explicit MaterialLayoutManager(const Vector<StaticStringA>& materialDirectories);
		~MaterialLayoutManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const MaterialLayout* getMaterialLayout(const FlyweightStringA& layoutName) const;

	private:
		MaterialLayoutMap _materialLayouts;
	};
}

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<MaterialDefinition, MaterialLayout>(const MaterialDefinition& rawData, MaterialLayout& binaryData);
}
#pragma endregion