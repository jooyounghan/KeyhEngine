#include "RhiSystemPch.h"
#include "ShaderCompiler.h"
#include "D3D12RhiConvert.h"
#include "RhiShaderReflectLayout.h"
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
		RhiShaderReflectLayout& shaderReflectLayout,
		EShaderStage shaderStage,
		const ShaderResourceBindingData& bindingData)
	{
		RhiShaderResourceBinding reflectedBinding;
		reflectedBinding._descriptorType = bindingData._descriptorType;
		reflectedBinding._shaderStage = shaderStage;
		reflectedBinding._shaderRegister = bindingData._shaderRegister;
		reflectedBinding._registerSpace = bindingData._registerSpace;
		reflectedBinding._bindCount = bindingData._bindCount;
		shaderReflectLayout.addBinding(reflectedBinding);
	}

	static bool reflectDxilShaderLayout(
		IDxcResult* compileResult,
		IDxcUtils* dxcUtils,
		EShaderStage shaderStage,
		RhiShaderReflectLayout& shaderReflectLayout)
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
		Microsoft::WRL::ComPtr<ID3D12ShaderReflection> shaderReflection;
		const HRESULT createReflectionResult = dxcUtils->CreateReflection(&reflectionBuffer, IID_PPV_ARGS(&shaderReflection));
		if (FAILED(createReflectionResult) || shaderReflection == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create DXIL shader reflection. HRESULT: 0x%X", createReflectionResult);
			return false;
		}

		D3D12_SHADER_DESC shaderDesc = {};
		const HRESULT shaderDescResult = shaderReflection->GetDesc(&shaderDesc);
		if (FAILED(shaderDescResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to read DXIL shader reflection description. HRESULT: 0x%X", shaderDescResult);
			return false;
		}

		for (uint32 bindingIndex = 0; bindingIndex < shaderDesc.BoundResources; ++bindingIndex)
		{
			D3D12_SHADER_INPUT_BIND_DESC bindingDesc = {};
			const HRESULT bindingDescResult = shaderReflection->GetResourceBindingDesc(bindingIndex, &bindingDesc);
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
			appendShaderResourceBinding(shaderReflectLayout, shaderStage, bindingData);
		}
		return true;
	}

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

	Microsoft::WRL::ComPtr<IDxcIncludeHandler> ShaderCompiler::createMaterialIncludeHandler(const StaticStringA& variantFilePath)
	{
		Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler;
		File file;
		if (_utils == nullptr || file.load(variantFilePath.c_str()) == false)
			return includeHandler;

		Microsoft::WRL::ComPtr<IDxcBlobEncoding> materialBlob;
		const HRESULT result = _utils->CreateBlob(file.getStringBuffer(), static_cast<uint32>(file.getFileSize()), DXC_CP_UTF8, &materialBlob);
		if (FAILED(result) || materialBlob == nullptr)
			return includeHandler;

		includeHandler = Microsoft::WRL::Make<MaterialIncludeHandler>(materialBlob);
		return includeHandler;
	}

	bool ShaderCompiler::loadShaderCache(const StaticStringA& shaderFilePath, const StaticStringA& shaderIncludePath, const StaticStringA& binaryFilePath,
		const StaticStringA& variantFilePath, const PipelineTemplate& pipelineTemplate,
		bool forceRebuild, ShaderCache& shaderCache)
	{
		bool isLatest = forceRebuild == false && FileUtil::isFileExist(binaryFilePath.c_str());
		if (isLatest)
		{
			const uint64 binaryTime = FileUtil::getFileTimeStamp(binaryFilePath.c_str());
			isLatest = binaryTime >= FileUtil::getFileTimeStamp(shaderFilePath.c_str());
			if (variantFilePath.empty() == false)
				isLatest = isLatest && binaryTime >= FileUtil::getFileTimeStamp(variantFilePath.c_str());
		}

		if (isLatest)
		{
			return ShaderCache::loadFromBinary(binaryFilePath, shaderCache);
		}

		if (_compiler == nullptr || _utils == nullptr)
			return false;

		Microsoft::WRL::ComPtr<IDxcIncludeHandler> materialIncludeHandler;
		IDxcIncludeHandler* includeHandler = getDefaultIncludeHandler();
		if (variantFilePath.empty() == false)
		{
			materialIncludeHandler = createMaterialIncludeHandler(variantFilePath);
			if (materialIncludeHandler == nullptr)
				return false;
			includeHandler = materialIncludeHandler.Get();
		}

		StaticStringW shaderFilePathW = StaticStringW::toWideString(shaderFilePath);
		StaticStringW includeDirectoryW = StaticStringW::toWideString(shaderIncludePath);
		const Vector<ShaderEntry>& shaderEntries = pipelineTemplate.getShaderEntryList();
		for (const ShaderEntry& shaderEntry : shaderEntries)
		{
			ShaderBinaryData binaryData = compileShader(shaderFilePathW, includeDirectoryW, shaderEntry.getStage(),
				shaderEntry.getEntryName(), shaderEntry.getShaderCompileVersion(), includeHandler, false);
			if (binaryData._shaderCacheBlob == nullptr)
				return false;

			ShaderBlob shaderBlob;
			shaderBlob._shaderBlob.allocate(binaryData._shaderCacheBlob->GetBufferSize());
			memcpy(shaderBlob._shaderBlob.getBuffer(), binaryData._shaderCacheBlob->GetBufferPointer(), binaryData._shaderCacheBlob->GetBufferSize());
			if (binaryData._rootSignatureCacheBlob != nullptr)
			{
				shaderBlob._rootSignatureBlob.allocate(binaryData._rootSignatureCacheBlob->GetBufferSize());
				memcpy(shaderBlob._rootSignatureBlob.getBuffer(), binaryData._rootSignatureCacheBlob->GetBufferPointer(), binaryData._rootSignatureCacheBlob->GetBufferSize());
			}
			shaderBlob._shaderReflectLayout = binaryData._shaderReflectLayout;
			shaderCache._shaderBlobs.insert(shaderEntry.getStage(), keyh::move(shaderBlob));
		}

		if (shaderCache.getShaderBlobs().empty())
			return false;

		ReflectSerializer::serializeToBinary(binaryFilePath.c_str(), &shaderCache);
		return true;
	}

    static void handleShaderCompileResult(HRESULT hr, IDxcResult* pResult)
    {
        KEYH_ASSERT_DEV(pResult != nullptr, "Compile Result must not nullptr");
		if (pResult == nullptr)
			return;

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
		if (FAILED(hr) || pResult == nullptr)
			return shaderBinaryData;

		HRESULT compileStatus = S_OK;
		if (FAILED(pResult->GetStatus(&compileStatus)) || FAILED(compileStatus))
			return shaderBinaryData;
        
        pResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBinaryData._shaderCacheBlob), nullptr);
		if (shaderBinaryData._shaderCacheBlob == nullptr)
			return shaderBinaryData;

		if (reflectDxilShaderLayout(pResult.Get(), _utils.Get(), shaderStage, shaderBinaryData._shaderReflectLayout) == false)
			return shaderBinaryData;

		if (pResult->HasOutput(DXC_OUT_ROOT_SIGNATURE))
        {
            pResult->GetOutput(DXC_OUT_ROOT_SIGNATURE, IID_PPV_ARGS(&shaderBinaryData._rootSignatureCacheBlob), nullptr);
        }
        return shaderBinaryData;
    }
#endif
}
