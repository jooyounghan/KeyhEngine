#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"
#include "Material.h"
#include "MaterialManager.h"
#include "EffectConstants.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, const utf8* relativePath
		, const utf8* fileExtension
		, MaterialManager* materialManager
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _emitterDataIndexGenerator(kMaxEmitterDataCount)
		, _materialManager(materialManager)
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "EmitterResourceManager requires an RHI device at construction.");
		KEYH_ASSERT(_materialManager != nullptr, "EmitterResourceManager requires a material manager at construction.");
	}

	void EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		if (resource == nullptr)
			return;

		// need to check when to call initializeMaterialGpuData
		if (resource->_simulationMaterial != nullptr
			&& _materialManager->prepareMaterial(resource->_simulationMaterial.get()) == false
			&& _materialManager->initializeMaterialGpuData(resource->_simulationMaterial.get()) == false
		)
		{
			KEYH_ASSERT_ARGS(false, "Failed to initialize GPU data for simulation material '%s' of emitter resource '%s'.",
				resource->_simulationMaterial->getMaterialName().c_str()
				, resourceName.c_str()
			);
			return;
		}

		if (resource->_renderMaterial != nullptr
			&& _materialManager->prepareMaterial(resource->_renderMaterial.get()) == false
			&& _materialManager->initializeMaterialGpuData(resource->_renderMaterial.get()) == false
			)
		{
			KEYH_ASSERT_ARGS(false, "Failed to initialize GPU data for render material '%s' of emitter resource '%s'.",
				resource->_renderMaterial->getMaterialName().c_str()
				, resourceName.c_str()
			);
			return;
		}
			
		resource->_emitterDataIndex = _emitterDataIndexGenerator.allocateIndex();
	}

	void EmitterResourceManager::onResourceUnload(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		if (resource->_emitterDataIndex.getIndex() != kInvalidUint32)
			_emitterDataIndexGenerator.deallocateIndex(resource->_emitterDataIndex);
	}
}
