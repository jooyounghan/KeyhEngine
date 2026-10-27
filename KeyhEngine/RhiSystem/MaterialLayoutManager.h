#pragma once
#include "MaterialConstant.h"
#include "IReflectObjectManager.h"

namespace keyh
{
	class MaterialLayout;
	
	using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;
	class MaterialLayoutManager : public IReflectObjectManager
	{
	public:
		MaterialLayoutManager(const Vector<StaticStringA>& materialDirectories);
		~MaterialLayoutManager() override = default;

	public:
		inline MaterialLayoutMap& getMaterialLayouts() { return _materialLayouts; }

	private:
		virtual void processImportedReflectObject(IReflectObject* reflectObject) override;

	private:
		MaterialLayoutMap _materialLayouts;	
	};

}

