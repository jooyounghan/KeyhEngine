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
    Vector<StaticStringA> materialDirectoryPaths;
    Vector<StaticStringA> pipelineDirectoryPaths;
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

    RhiPipelineManager rhiPipelineManager(&rhiBackendManager, &materialManager,
#if defined KEYH_SHADER_COMPILER_ENABLED
        & shaderCompiler
#endif
    );

	rhiPipelineManager.initialize();

    return 1;
}
