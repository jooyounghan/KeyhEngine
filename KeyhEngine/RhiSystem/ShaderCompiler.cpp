#include "RhiSystemPch.h"
#include "ShaderCompiler.h"
#include "D3D12RhiConvert.h"
#include "ShaderCache.h"
#include "PipelineTemplate.h"
#include "MaterialIncludeHandler.h"

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	struct ShaderResourceBindingData
	{
		EDescriptorType _descriptorType = EDescriptorType::Count;
		uint32 _shaderRegister = 0;
		uint32 _registerSpace = 0;
		uint32 _bindCount = 0;
	};

	static void appendShaderResourceBinding(
		RhiShaderReflection& shaderReflection,
		EShaderStage shaderStage,
		const ShaderResourceBindingData& bindingData)
	{
		RhiShaderResourceBinding reflectedBinding;
		reflectedBinding._descriptorType = bindingData._descriptorType;
		reflectedBinding._shaderStage = shaderStage;
		reflectedBinding._shaderRegister = bindingData._shaderRegister;
		reflectedBinding._registerSpace = bindingData._registerSpace;
		reflectedBinding._bindCount = bindingData._bindCount;
		shaderReflection.addBinding(reflectedBinding);
	}

	static bool reflectDxilShaderResources(
		IDxcResult* compileResult,
		IDxcUtils* dxcUtils,
		EShaderStage shaderStage,
		RhiShaderReflection& shaderReflection)
	{
		KEYH_ASSERT_DEV(compileResult != nullptr, "DXIL reflection requires a completed DXC result.");
		KEYH_ASSERT_DEV(dxcUtils != nullptr, "DXIL reflection requires initialized DXC utilities.");
		if (compileResult == nullptr || dxcUtils == nullptr)
			return false;

		Microsoft::WRL::ComPtr<IDxcBlob> reflectionBlob;
		const HRESULT reflectionOutputResult = compileResult->GetOutput(DXC_OUT_REFLECTION, IID_PPV_ARGS(&reflectionBlob), nullptr);
		if (FAILED(reflectionOutputResult) || reflectionBlob == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "DXC did not provide DXIL reflection output. HRESULT: 0x%X", reflectionOutputResult);
			return false;
		}

		DxcBuffer reflectionBuffer = {};
		reflectionBuffer.Ptr = reflectionBlob->GetBufferPointer();
		reflectionBuffer.Size = reflectionBlob->GetBufferSize();
		Microsoft::WRL::ComPtr<ID3D12ShaderReflection> dxilShaderReflection;
		const HRESULT createReflectionResult = dxcUtils->CreateReflection(&reflectionBuffer, IID_PPV_ARGS(&dxilShaderReflection));
		if (FAILED(createReflectionResult) || dxilShaderReflection == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create DXIL shader reflection. HRESULT: 0x%X", createReflectionResult);
			return false;
		}

		D3D12_SHADER_DESC shaderDesc = {};
		const HRESULT shaderDescResult = dxilShaderReflection->GetDesc(&shaderDesc);
		if (FAILED(shaderDescResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to read DXIL shader reflection description. HRESULT: 0x%X", shaderDescResult);
			return false;
		}

		for (uint32 bindingIndex = 0; bindingIndex < shaderDesc.BoundResources; ++bindingIndex)
		{
			D3D12_SHADER_INPUT_BIND_DESC bindingDesc = {};
			const HRESULT bindingDescResult = dxilShaderReflection->GetResourceBindingDesc(bindingIndex, &bindingDesc);
			EDescriptorType descriptorType = EDescriptorType::Count;
			if (FAILED(bindingDescResult) || toRhiDescriptorType(bindingDesc, &descriptorType) == false)
			{
				KEYH_ASSERT_ARGS(false, "DXIL reflected a shader binding type that is not supported by RHI layout. Binding index: %u", bindingIndex);
				return false;
			}

			ShaderResourceBindingData bindingData;
			bindingData._descriptorType = descriptorType;
			bindingData._shaderRegister = bindingDesc.BindPoint;
			bindingData._registerSpace = bindingDesc.Space;
			bindingData._bindCount = bindingDesc.BindCount;
			appendShaderResourceBinding(shaderReflection, shaderStage, bindingData);
		}
		return true;
	}
#endif

	ShaderCompiler::ShaderCompiler()
	{
#if defined KEYH_SHADER_COMPILER_ENABLED
		DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&_compiler));
		DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&_utils));
		_utils->CreateDefaultIncludeHandler(_defaultIncludeHandler.GetAddressOf());
#endif
	}
	
#if defined KEYH_SHADER_COMPILER_ENABLED
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> createMaterialIncludeHandler(
		IDxcUtils* utils
		, const utf8* variantFilePath
	)
	{
		Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler;
		File file;
		if (utils == nullptr || file.load(variantFilePath) == false)
			return includeHandler;

		Microsoft::WRL::ComPtr<IDxcBlobEncoding> materialBlob;
		const HRESULT result = utils->CreateBlob(file.getStringBuffer(), static_cast<uint32>(file.getFileSize()), DXC_CP_UTF8, &materialBlob);
		if (FAILED(result) || materialBlob == nullptr)
			return includeHandler;

		includeHandler = Microsoft::WRL::Make<MaterialIncludeHandler>(materialBlob);
		return includeHandler;
	}

    static bool handleShaderCompileResult(HRESULT hr, IDxcResult* pResult)
    {
		KEYH_ASSERT_DEV(pResult != nullptr, "Compile result must not be null.");

		if (FAILED(hr) || pResult == nullptr)
			return false;

		HRESULT compileStatus = E_FAIL;
		if (FAILED(pResult->GetStatus(&compileStatus)))
			return false;

		IDxcBlobUtf8* pErrors = nullptr;
		if (SUCCEEDED(pResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&pErrors), nullptr)))
		{
			if (pErrors != nullptr)
			{
				if (pErrors->GetStringLength() > 0)
					OutputDebugStringA(pErrors->GetStringPointer());

				pErrors->Release();
			}
		}

		const bool isSuccess = SUCCEEDED(compileStatus);
		KEYH_ASSERT_DEV(isSuccess, "Shader compilation failed!");
		return isSuccess;
    }

    bool ShaderCompiler::compileShader(
		const StringViewA& shaderFilePath
		, const StringViewA& shaderIncludePath
		, const StringViewA& materialFilePath
		, const StringViewA& entryPointName
		, const StringViewA& shaderCompileVersion
		, bool useDebugOption
		, ShaderBlob& shaderBlobOut
	) const
    {
        File file;
        if (!file.load(shaderFilePath.c_str()))
            return false;

        DxcBuffer sourceBuffer = {};
        sourceBuffer.Ptr = file.getStringBuffer();
        sourceBuffer.Size = file.getFileSize();
        sourceBuffer.Encoding = DXC_CP_UTF8;

        Vector<LPCWSTR> arguments;
		{
			arguments.push_back(L"-I");
			StaticStringW shaderIncludePathW = StaticStringW::toWideString(shaderIncludePath.c_str(), shaderIncludePath.length());
			arguments.push_back(shaderIncludePathW.c_str());

			arguments.push_back(L"-E");
			StaticStringW entryPointNameW = StaticStringW::toWideString(entryPointName.c_str(), entryPointName.length());
			arguments.push_back(entryPointNameW.c_str());

			arguments.push_back(L"-T");
			StaticStringW shaderCompileVersionW = StaticStringW::toWideString(shaderCompileVersion.c_str(), shaderCompileVersion.length());
			arguments.push_back(shaderCompileVersionW.c_str());

			arguments.push_back(useDebugOption ? DXC_ARG_DEBUG : DXC_ARG_OPTIMIZATION_LEVEL3);
		}

		IDxcIncludeHandler* includeHandler = _defaultIncludeHandler.Get();

		Microsoft::WRL::ComPtr<IDxcIncludeHandler> materialIncludeHandler;
		if (materialFilePath.empty() == false)
		{
			materialIncludeHandler = createMaterialIncludeHandler(_utils.Get(), materialFilePath.c_str());
			if (materialIncludeHandler == nullptr)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Failed to create MaterialIncludeHandler[%s]", materialFilePath.c_str());
				return false;
			}
			includeHandler = materialIncludeHandler.Get();
		}

        Microsoft::WRL::ComPtr<IDxcResult> pResult;
        HRESULT hr = _compiler->Compile(
            &sourceBuffer,
            arguments.data(),
            static_cast<uint32_t>(arguments.size()),
            includeHandler,
            IID_PPV_ARGS(&pResult)
        );

		if (handleShaderCompileResult(hr, pResult.Get()) == false)
			return false;

        pResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBinaryData._shaderCacheBlob), nullptr);
		if (shaderBinaryData._shaderCacheBlob == nullptr)
			return shaderBinaryData;

		if (reflectDxilShaderResources(pResult.Get(), _utils.Get(), shaderStage, shaderBinaryData._shaderReflection) == false)
			return shaderBinaryData;

		if (pResult->HasOutput(DXC_OUT_ROOT_SIGNATURE))
        {
            pResult->GetOutput(DXC_OUT_ROOT_SIGNATURE, IID_PPV_ARGS(&shaderBinaryData._rootSignatureCacheBlob), nullptr);
        }
        return shaderBinaryData;
    }
#endif
}
