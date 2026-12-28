#include "RenderSystemPch.h"
#include "EmitterResourceManager.h"
#include "EffectConstants.h"
#include "TextureManager.h"

namespace keyh
{
	EmitterResourceManager::EmitterResourceManager(
		IRhiDevice* rhiDevice
		, const utf8* relativePath
		, const utf8* fileExtension
		, MaterialManager* materialManager
		, TextureManager* textureManager
	)
		: ReflectiveResourceLoader<EmitterData>(relativePath, fileExtension)
		, _rhiDevice(rhiDevice)
		, _emitterDataIndexGenerator(kMaxEmitterDataCount)
		, _materialManager(materialManager)
		, _textureManager(textureManager)
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "EmitterResourceManager requires an RHI device at construction.");
		KEYH_ASSERT(_materialManager != nullptr, "EmitterResourceManager requires a material manager at construction.");
		KEYH_ASSERT(_textureManager != nullptr, "EmitterResourceManager requires a texture manager at construction.");
	}

	bool EmitterResourceManager::onResourceLoad(
		const FlyweightStringA& resourceName
		, EmitterData* resource
	)
	{
		EmitterTextureData& baseTexture = resource->_emitterRenderData._baseTexture;
		if (baseTexture._columns == 0 || baseTexture._rows == 0)
			return false;
		const bool hasBaseTexture = baseTexture._textureData.getTextureName() != FlyweightStringA::Empty;

		// Resolve every dependency before requesting GPU uploads.
		if (_materialManager->prepareMaterial(resource->_simulationMaterial.get()) == false
			|| _materialManager->prepareMaterial(resource->_renderMaterial.get()) == false)
			return false;

		if (hasBaseTexture && _textureManager->prepareTexture(&baseTexture._textureData) == false)
			return false;

		if (_materialManager->initializeMaterialGpuData(resource->_simulationMaterial.get()) == false
			|| _materialManager->initializeMaterialGpuData(resource->_renderMaterial.get()) == false)
			return false;

		if (hasBaseTexture && _textureManager->initializeTextureGpuData(&baseTexture._textureData) == false)
			return false;

		resource->_emitterDataIndex = _emitterDataIndexGenerator.allocateIndex();
		return resource->_emitterDataIndex.getIndex() != kInvalidUint32;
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
