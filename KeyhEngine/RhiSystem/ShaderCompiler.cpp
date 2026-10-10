#include "RhiSystemPch.h"
#include "ShaderCompiler.h"

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> ShaderCompiler::_defaultIncludeHandler;

	void ShaderCompiler::initialize()
	{
		DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&_compiler));
		DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&_utils));

		if (_defaultIncludeHandler == nullptr)
		{
			_utils->CreateDefaultIncludeHandler(_defaultIncludeHandler.GetAddressOf());
		}
	}

    static StaticStringW getTargetProfile(EShaderStage shaderStage, const FlyweightStringW& shaderCompileVersion)
    {
        constexpr const wchar_t* shaderProfiles[] =
        {
            L"cs_", // Compute Shader
            L"vs_", // Vertex Shader
            L"ps_", // Pixel Shader
            L"hs_", // Hull Shader
            L"ds_", // Domain Shader
            L"gs_", // Geometry Shader
            L"as_", // Amplification Shader
            L"ms_"  // Mesh Shader
        };
		constexpr size_t shaderProfileLength = sizeof(L"xx_") / sizeof(wchar_t) - 1;

        const size_t shaderTypeIndex = static_cast<size_t>(shaderStage);
		StaticBuffer<wchar_t, 16> targetProfileBuffer;
		targetProfileBuffer.write(shaderProfiles[shaderTypeIndex], shaderProfileLength);
        targetProfileBuffer.write(shaderCompileVersion.c_str(), shaderCompileVersion.size());
        
        return StaticStringW(targetProfileBuffer.getBuffer(), targetProfileBuffer.size());
    }

    static void handleShaderCompileResult(HRESULT hr, IDxcResult* pResult)
    {
        KEYH_ASSERT_DEV(pResult != nullptr, "Compile Result must not nullptr");

        IDxcBlobUtf8* pErrors = nullptr;
        HRESULT logHr = pResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&pErrors), nullptr);

        bool isShaderCompileFailed = FAILED(hr);

        if (SUCCEEDED(logHr) && pErrors != nullptr)
        {
            if (pErrors->GetStringLength() > 0)
            {
                isShaderCompileFailed |= true;
                OutputDebugStringA(static_cast<const char*>(pErrors->GetBufferPointer()));
            }
            pErrors->Release();
        }

        if (isShaderCompileFailed)
        {
            KEYH_ASSERT_DEV(isShaderCompileFailed == false, "Shader compilation failed!");
        }
    }

    ShaderBinaryData ShaderCompiler::compileShader(
        const StaticStringW& shaderFilePath
        , const StaticStringW& shaderIncludePath
        , EShaderStage shaderStage
        , const StaticStringW& entryPoint
        , const StaticStringW& shaderCompileVersion
        , IDxcIncludeHandler* includeHandler /*= nullptr*/
		, bool isDevShader
		, bool isSpirv
	)
    {
        ShaderBinaryData shaderBinaryData;

        File file;
        if (!file.load(shaderFilePath.c_str()))
            return shaderBinaryData;

        DxcBuffer sourceBuffer = {};
        sourceBuffer.Ptr = file.getStringBuffer();;
        sourceBuffer.Size = file.getFileSize();
        sourceBuffer.Encoding = DXC_CP_UTF8;

        Vector<LPCWSTR> arguments;

        arguments.push_back(L"-I");
        arguments.push_back(shaderIncludePath.c_str());

        arguments.push_back(L"-E");
        arguments.push_back(entryPoint.c_str());

        arguments.push_back(L"-T");
        arguments.push_back(shaderCompileVersion.c_str());

		if (isSpirv)
		{
			arguments.push_back(L"-spirv");
			arguments.push_back(L"-fspv-target-env=vulkan1.2");
			arguments.push_back(L"-fvk-use-dx-layout");
		}

        if (isDevShader)
        {
            arguments.push_back(DXC_ARG_DEBUG);
        }
        else
        {
            arguments.push_back(DXC_ARG_OPTIMIZATION_LEVEL3);
        }

        Microsoft::WRL::ComPtr<IDxcResult> pResult;

        HRESULT hr = _compiler->Compile(
            &sourceBuffer,
            arguments.data(),
            static_cast<uint32_t>(arguments.size()),
            includeHandler,
            IID_PPV_ARGS(&pResult)
        );

        handleShaderCompileResult(hr, pResult.Get());
        
        pResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBinaryData._shaderCacheBlob), nullptr);
		// Vulkan pipeline layouts are built by the application from SPIR-V resource requirements; DXC's serialized root signature is D3D12-specific.
		if (isSpirv == false && pResult->HasOutput(DXC_OUT_ROOT_SIGNATURE))
        {
            pResult->GetOutput(DXC_OUT_ROOT_SIGNATURE, IID_PPV_ARGS(&shaderBinaryData._rootSignatureCacheBlob), nullptr);
        }
        return shaderBinaryData;
    }
#endif
}
