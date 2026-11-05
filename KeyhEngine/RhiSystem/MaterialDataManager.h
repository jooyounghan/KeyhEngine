#pragma once
#include "IReflectObjectImporter.h"

namespace keyh
{
	class MaterialDefinition;
	class MaterialData;
	
	using MaterialDataMap = HashMap<FlyweightStringA, Ptr<MaterialData>>;
	class MaterialDataManager : public IReflectObjectImporter
	{
	public:
		explicit MaterialDataManager(const Vector<StaticStringA>& materialDirectories);
		~MaterialDataManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const MaterialData* getMaterialData(const FlyweightStringA& materialName) const;

	private:
		MaterialDataMap _materialDatas;
	};
}

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<MaterialDefinition, MaterialData>(const MaterialDefinition& rawData, MaterialData& binaryData);
}
#pragma endregion