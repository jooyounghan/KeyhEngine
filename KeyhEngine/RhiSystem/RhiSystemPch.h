#pragma region Windows Platform
#if defined(KEYH_PLATFORM_WINDOWS)
#include <windows.h>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <d3d12.h>
#include <dxcapi.h>
#include <dxgi1_6.h>
#include <d3d12shader.h>
#include <vulkan/vulkan.h>
#include <spirv-reflect/spirv_reflect.h>

#include "D3D12RhiEnum.h"

#pragma comment(lib, "dxcompiler.lib")
#else
#endif
#pragma endregion

#if defined(KEYH_PLATFORM_WINDOWS) && defined(KEYH_DEV)
#define KEYH_SHADER_COMPILER_ENABLED
#endif
#include "BaseDataManager.h"
#include "MaterialManager.h"
