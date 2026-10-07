#include "ShaderCompiler.h"
#include <iostream>
#include <cstring>

#include "RhiPipelineManager.h"
#include "RhiBackendManager.h"

using namespace keyh;

int main(int argc, char* argv[])
{
    CommandLineManager& commandLineManager = CommandLineManager::getInstance();
    commandLineManager.registerCommandLines(argc, argv);

    ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
    resourcePathManager.initializeResourcePaths();

    RhiBackendManager rhiBackendManager;
#if defined KEYH_SHADER_COMPILER_ENABLED
    ShaderCompiler shaderCompiler;
    shaderCompiler.initialize();
#endif

    MaterialManager materialManager(&rhiBackendManager,
#if defined KEYH_SHADER_COMPILER_ENABLED
        & shaderCompiler
#endif
    );
    materialManager.initialize();

    RhiPipelineManager rhiPipelineManager(&rhiBackendManager,
#if defined KEYH_SHADER_COMPILER_ENABLED
        & shaderCompiler
#endif
    );

	rhiPipelineManager.setVariantNamesGetter(&materialManager, &MaterialManager::getMaterialVariantNames);

#if defined KEYH_SHADER_COMPILER_ENABLED
	rhiPipelineManager.setVariantRawPathGetter(&materialManager, &MaterialManager::getMaterialHlslFilePath);
	rhiPipelineManager.setVariantShaderCachePathGetter(&materialManager, &MaterialManager::getMaterialShaderCachePath);
	rhiPipelineManager.setVariantIncludeHandlerGetter(&materialManager, &MaterialManager::requestMaterialIncludeHandler);
#endif

	rhiPipelineManager.initialize();

    return 1;
}