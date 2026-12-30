#include "ShaderCompiler.h"

#include "MaterialManager.h"
#include "Material.h"
#include "ShaderRegistryManager.h"

#include "RhiBackendManager.h"
#include "RhiPipelineManager.h"

#include "IRhiInstance.h"
#include "IRhiCommandQueue.h"
#include "IRhiSwapChain.h"
#include "IRhiFence.h"
#include "IRhiTexture.h"
#include "IRhiSampler.h"
#include "IRhiDevice.h"
#include "IRhiBuffer.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "RhiResourceTransition.h"
#include "D3D12Device.h"
#include "D3D12CommandList.h"

#include "RhiUploadManager.h"
#include "MeshResourceManager.h"
#include "MeshData.h"

#include "TextureManager.h"
#include "RhiSamplerManager.h"
#include "TextureData.h"

#include "EmitterResourceManager.h"

#include "EffectManager.h"
#include "EffectContext.h"
#include "EmitterContext.h"
#include "EmitterData.h"
#include "Emitter.h"

#include "UIRenderer.h"
#include "UIFontManager.h"
#include "UIViewData.h"
#include "UIViewManager.h"

#include "Matrix.h"
#include "Quaternion.h"

using namespace keyh;

static constexpr uint32 kMeshFrameBufferAlignment = 256;
static constexpr float kMeshSpecularPower = 32.0f;

static constexpr uint32 kWidth = 1280;
static constexpr uint32 kHeight = 960;

struct MeshFrameData
{
    Matrix _viewProjection;
    float _cameraPosition[3];
    float _specularPower = kMeshSpecularPower;
    uint32 _diffuseIndex = kInvalidUint32;
    uint32 _specularIndex = kInvalidUint32;
    uint32 _normalIndex = kInvalidUint32;
    uint32 _samplerIndex = kInvalidUint32;
};
KEYH_STATIC_ASSERT(sizeof(MeshFrameData) == 96, "MeshFrameData must match the shader constant buffer layout.");

static const wchar_t* kTestWindowClassName = L"KeyhRhiPipelineTestWindow";
static float3 gCameraPosition(0.0f, 1.0f, -5.0f);
static float gCameraYaw = 0.0f;
static float gCameraPitch = 0.0f;
static bool gIsMouseCaptured = false;
static POINT gPreviousMousePosition = {};

static LRESULT CALLBACK testWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_RBUTTONDOWN)
	{
		gIsMouseCaptured = true;
		gPreviousMousePosition.x = static_cast<LONG>(static_cast<short>(LOWORD(lParam)));
		gPreviousMousePosition.y = static_cast<LONG>(static_cast<short>(HIWORD(lParam)));
		::SetCapture(window);
		return 0;
	}
	if (message == WM_RBUTTONUP)
	{
		gIsMouseCaptured = false;
		::ReleaseCapture();
		return 0;
	}
	if (message == WM_MOUSEMOVE && gIsMouseCaptured && (wParam & MK_RBUTTON) != 0)
	{
		const LONG mouseX = static_cast<LONG>(static_cast<short>(LOWORD(lParam)));
		const LONG mouseY = static_cast<LONG>(static_cast<short>(HIWORD(lParam)));
		const LONG deltaX = mouseX - gPreviousMousePosition.x;
		const LONG deltaY = mouseY - gPreviousMousePosition.y;
		gPreviousMousePosition.x = mouseX;
		gPreviousMousePosition.y = mouseY;
		gCameraYaw += static_cast<float>(deltaX) * 0.003f;
		gCameraPitch += static_cast<float>(deltaY) * 0.003f;
		if (gCameraPitch < -1.55f) gCameraPitch = -1.55f;
		if (gCameraPitch > 1.55f) gCameraPitch = 1.55f;
		return 0;
	}
    if (message == WM_DESTROY)
    {
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(window, message, wParam, lParam);
}

static void updateCamera(HWND window, float deltaTime)
{
	if (::GetForegroundWindow() != window)
		return;

	const Quaternion cameraRotation = Quaternion::fromEuler(float3(gCameraPitch, gCameraYaw, 0.0f));
	const float3 forward = cameraRotation.rotate(float3(0.0f, 0.0f, 1.0f));
	const float3 right = cameraRotation.rotate(float3(1.0f, 0.0f, 0.0f));
	float movementForward = 0.0f;
	float movementRight = 0.0f;
	float movementUp = 0.0f;
	if ((::GetAsyncKeyState('W') & 0x8000) != 0) movementForward += 1.0f;
	if ((::GetAsyncKeyState('S') & 0x8000) != 0) movementForward -= 1.0f;
	if ((::GetAsyncKeyState('D') & 0x8000) != 0) movementRight += 1.0f;
	if ((::GetAsyncKeyState('A') & 0x8000) != 0) movementRight -= 1.0f;
	if ((::GetAsyncKeyState('E') & 0x8000) != 0) movementUp += 1.0f;
	if ((::GetAsyncKeyState('Q') & 0x8000) != 0) movementUp -= 1.0f;

	float movementSpeed = 10.0f * deltaTime;
	if ((::GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0)
		movementSpeed *= 10.0f;
	gCameraPosition += forward * (movementForward * movementSpeed);
	gCameraPosition += right * (movementRight * movementSpeed);
	gCameraPosition += float3(0.0f, movementUp * movementSpeed, 0.0f);
}

static Matrix createViewProjectionMatrix(float aspectRatio)
{
	const Quaternion cameraRotation = Quaternion::fromEuler(float3(gCameraPitch, gCameraYaw, 0.0f));
	const Matrix cameraTransform = Matrix::compose(gCameraPosition, cameraRotation, float3::One);
	const Matrix viewMatrix = cameraTransform.inverse();
	const float fovRadians = 60.0f * 0.017453292519943295f;
	const float yScale = 1.0f / tanf(fovRadians * 0.5f);
	const float nearPlane = 0.1f;
	const float farPlane = 1000.0f;
	const float inverseDepthRange = 1.0f / (farPlane - nearPlane);

	Matrix projectionMatrix(0.0f);
	projectionMatrix.at(0, 0) = yScale / aspectRatio;
	projectionMatrix.at(1, 1) = yScale;
	projectionMatrix.at(2, 2) = farPlane * inverseDepthRange;
	projectionMatrix.at(2, 3) = -(nearPlane * farPlane) * inverseDepthRange;
	projectionMatrix.at(3, 2) = 1.0f;
	return projectionMatrix * viewMatrix;
}

static HWND createTestWindow()
{
    HINSTANCE instance = ::GetModuleHandleW(nullptr);
    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = testWindowProcedure;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kTestWindowClassName;
    if (::RegisterClassW(&windowClass) == 0 && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;

    const DWORD windowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT windowRect = { 0, 0, static_cast<LONG>(kWidth), static_cast<LONG>(kHeight) };
    if (::AdjustWindowRect(&windowRect, windowStyle, FALSE) == FALSE)
        return nullptr;

    return ::CreateWindowExW(0, kTestWindowClassName, L"Keyh RHI Pipeline Test", windowStyle,
        CW_USEDEFAULT, CW_USEDEFAULT, windowRect.right - windowRect.left, windowRect.bottom - windowRect.top,
        nullptr, nullptr, instance, nullptr);
}

struct TestContext
{
    IRhiDevice* _rhiDevice = nullptr;
    RhiUploadManager* _uploadManager = nullptr;
    MaterialManager* _materialManager = nullptr;
    RhiSamplerManager* _samplerManager = nullptr;
    RhiPipelineManager* _pipelineManager = nullptr;
    IRhiCommandList* _commandLists[3] = {};
    RHISwapChainDesc _swapChainDesc;
    Matrix _viewProjection;
};

class ITestExample
{
public:
    virtual ~ITestExample() = default;
    virtual bool initialize(TestContext& context) = 0;
    virtual bool update(TestContext& context, float deltaTime) { return true; }
    virtual void recordSimulation(TestContext& context, float deltaTime) {}
    virtual void draw(TestContext& context, IRhiCommandList* commandList) = 0;
    virtual void shutdown(TestContext& context) {}
    virtual uint32 getCommandListCount() const { return 1; }
    virtual bool usesDepthBuffer() const { return true; }
};

class MeshExample : public ITestExample
{
public:
    bool initialize(TestContext& context) override
    {
        _pipeline = context._pipelineManager->getPipelineObject(ShaderTag::getShaderID(FlyweightStringA("MeshTestPipeline")));
        if (_pipeline == nullptr)
            return false;
        _meshResourceManager = makePtr<MeshResourceManager>(context._rhiDevice, context._uploadManager,
            "Mesh", ".mesh", context._materialManager);
        _textureManager = makePtr<TextureManager>(context._rhiDevice, context._uploadManager, "", ".dds");
        _meshDataHandle = makePtr<ResourceHandle<MeshData>>(_meshResourceManager->requestResource(FlyweightStringA("Paladin_J_Nordstrom")));
        _diffuseHandle = makePtr<ResourceHandle<TextureData>>(_textureManager->requestResource(FlyweightStringA("Mesh\\Texture\\Paladin_diffuse")));
        _specularHandle = makePtr<ResourceHandle<TextureData>>(_textureManager->requestResource(FlyweightStringA("Mesh\\Texture\\Paladin_specular")));
        _normalHandle = makePtr<ResourceHandle<TextureData>>(_textureManager->requestResource(FlyweightStringA("Mesh\\Texture\\Paladin_normal")));
        if (_meshDataHandle->isValid() == false || _diffuseHandle->isValid() == false
            || _specularHandle->isValid() == false || _normalHandle->isValid() == false)
            return false;
        if (_textureManager->initializeTextureGpuData(_diffuseHandle->get()) == false
            || _textureManager->initializeTextureGpuData(_specularHandle->get()) == false
            || _textureManager->initializeTextureGpuData(_normalHandle->get()) == false)
            return false;
        context._uploadManager->waitForUploads();
        MeshData* meshData = _meshDataHandle->get();
        if (_diffuseHandle->get()->isReady() == false || _specularHandle->get()->isReady() == false
            || _normalHandle->get()->isReady() == false || meshData->getVertexBuffers().size() < 2
            || meshData->getVertexBuffers()[0].isValid() == false
            || meshData->getVertexBuffers()[1].isValid() == false
            || meshData->getIndexBuffer().isValid() == false)
            return false;
        _frameData._diffuseIndex = _diffuseHandle->get()->getTextureIndex();
        _frameData._specularIndex = _specularHandle->get()->getTextureIndex();
        _frameData._normalIndex = _normalHandle->get()->getTextureIndex();
        _frameData._samplerIndex = context._samplerManager->getLinearWrapSamplerIndex();
        if (_frameData._diffuseIndex == kInvalidUint32 || _frameData._specularIndex == kInvalidUint32
            || _frameData._normalIndex == kInvalidUint32)
            return false;
        RhiBufferDesc desc;
        desc._dimension = EResourceDimension::Buffer;
        desc._width = static_cast<uint32>(MemoryUtil::align(sizeof(MeshFrameData), kMeshFrameBufferAlignment));
        _frameBuffer = context._rhiDevice->createBuffer(desc, EHeapType::Upload);
        return _frameBuffer != nullptr;
    }

    bool update(TestContext& context, float deltaTime) override
    {
        _meshResourceManager->update(deltaTime);
        _textureManager->update(deltaTime);
        _frameData._viewProjection = context._viewProjection;
        _frameData._cameraPosition[0] = gCameraPosition._x;
        _frameData._cameraPosition[1] = gCameraPosition._y;
        _frameData._cameraPosition[2] = gCameraPosition._z;
        // The main loop waits for the previous frame before rewriting this buffer.
        void* data = _frameBuffer->map();
        if (data == nullptr)
            return false;
        memcpy(data, &_frameData, sizeof(_frameData));
        _frameBuffer->unmap();
        return true;
    }

    void draw(TestContext& context, IRhiCommandList* commandList) override
    {
        MeshData* meshData = _meshDataHandle->get();
        const RhiVertexBufferView views[] = {
            *meshData->getVertexBuffers()[0].getResourceView(),
            *meshData->getVertexBuffers()[1].getResourceView()
        };
        commandList->setPipeline(_pipeline);
        commandList->setPipelineResourceBuffer(1, _frameBuffer.get());
        commandList->setVertexBuffers(views, 0, 2);
        commandList->setIndexBuffer(meshData->getIndexBuffer().getResourceView());
        commandList->drawIndexedInstanced(meshData->getIndexCount(), 1, 0, 0, 0);
    }

private:
    Ptr<MeshResourceManager> _meshResourceManager;
    Ptr<TextureManager> _textureManager;
    Ptr<ResourceHandle<MeshData>> _meshDataHandle;
    Ptr<ResourceHandle<TextureData>> _diffuseHandle;
    Ptr<ResourceHandle<TextureData>> _specularHandle;
    Ptr<ResourceHandle<TextureData>> _normalHandle;
    Ptr<IRhiBuffer> _frameBuffer;
    MeshFrameData _frameData;
    const IRhiPipelineObject* _pipeline = nullptr;
};

class MaterialTriangleExample : public ITestExample
{
public:
    bool initialize(TestContext& context) override
    {
        const FlyweightStringA pipelineName("TestPipeline");
        const FlyweightStringA materialNames[] = {
            FlyweightStringA("TestMaterial_1"), FlyweightStringA("TestMaterial_2")
        };
        for (uint32 i = 0; i < 2; ++i)
        {
            _pipelines[i] = context._pipelineManager->getPipelineObject(ShaderTag::getShaderID(pipelineName, materialNames[i]));
            _materials[i] = context._materialManager->createMaterial(materialNames[i]);
            if (_pipelines[i] == nullptr || _materials[i] == nullptr
                || context._materialManager->initializeMaterialGpuData(_materials[i].get()) == false)
                return false;
        }
        context._uploadManager->waitForUploads();
        struct TriangleVertex
        {
            float _position[3];
            float _normal[3];
            float _texCoord[2];
        };
        const TriangleVertex vertices[] = {
            { { 0.0f, 0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.5f, 0.0f } },
            { { 0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 1.0f } },
            { { -0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f } }
        };
        const uint16 indices[] = { 0, 1, 2 };
        RhiBufferDesc desc;
        desc._dimension = EResourceDimension::Buffer;
        desc._width = sizeof(vertices);
        _vertexBuffer = context._rhiDevice->createBuffer(desc, EHeapType::Upload);
        if (_vertexBuffer == nullptr)
            return false;
        void* vertexData = _vertexBuffer->map();
        if (vertexData == nullptr)
            return false;
        memcpy(vertexData, vertices, sizeof(vertices));
        _vertexBuffer->unmap();
        desc._width = sizeof(indices);
        _indexBuffer = context._rhiDevice->createBuffer(desc, EHeapType::Upload);
        if (_indexBuffer == nullptr)
            return false;
        void* indexData = _indexBuffer->map();
        if (indexData == nullptr)
            return false;
        memcpy(indexData, indices, sizeof(indices));
        _indexBuffer->unmap();
        _vertexView._buffer = _vertexBuffer.get();
        _vertexView._sizeInBytes = sizeof(vertices);
        _vertexView._strideInBytes = sizeof(TriangleVertex);
        _indexView._buffer = _indexBuffer.get();
        _indexView._sizeInBytes = sizeof(indices);
        _indexView._format = EIndexFormat::UInt16;
        return true;
    }

    void draw(TestContext& context, IRhiCommandList* commandList) override
    {
        commandList->setVertexBuffers(&_vertexView, 0, 1);
        commandList->setIndexBuffer(&_indexView);
        for (uint32 i = 0; i < 2; ++i)
        {
            commandList->setPipeline(_pipelines[i]);
            const uint32 materialIndex = _materials[i]->getMaterialIndex();
            commandList->setPushConstants(0, &materialIndex, sizeof(materialIndex));
            commandList->drawIndexedInstanced(3, 1, 0, 0, 0);
        }
    }

private:
    Ptr<Material> _materials[2];
    Ptr<IRhiBuffer> _vertexBuffer;
    Ptr<IRhiBuffer> _indexBuffer;
    RhiVertexBufferView _vertexView;
    RhiIndexBufferView _indexView;
    const IRhiPipelineObject* _pipelines[2] = {};
};

class EffectExample : public ITestExample
{
public:
    bool initialize(TestContext& context) override
    {
        _effectManager = makePtr<EffectManager>(context._rhiDevice, context._uploadManager, context._pipelineManager, context._samplerManager);
        _textureManager = makePtr<TextureManager>(context._rhiDevice, context._uploadManager, "", ".dds");
        _emitterResourceManager = makePtr<EmitterResourceManager>(
            context._rhiDevice, "Effect\\Emitter", ".emitter", context._materialManager, _textureManager.get());
        _emitterDataHandle = makePtr<ResourceHandle<EmitterData>>(_emitterResourceManager->requestResource("TestEmitter"));
        if (_emitterDataHandle->isValid() == false)
            return false;
        _emitter.initialize(_emitterDataHandle->get());
        _effectManager->getEmitterContext()->registerEmitter(&_emitter);
        _isRegistered = true;
        return true;
    }

    bool update(TestContext& context, float deltaTime) override
    {
        _emitter.update(deltaTime);
        EmitterContext* emitterContext = _effectManager->getEmitterContext();
        emitterContext->swapBuffers();
        emitterContext->updateEmitterBlockBuffer();
        return true;
    }

    void recordSimulation(TestContext& context, float deltaTime) override
    {
        EmitterContext* emitterContext = _effectManager->getEmitterContext();
        emitterContext->updateParticleBlockGpu(context._commandLists[0]);
        emitterContext->simulateParticleBlocks(context._commandLists[1], deltaTime);
    }

    void draw(TestContext& context, IRhiCommandList* commandList) override
    {
        _effectManager->getEmitterContext()->renderParticleBlocks(
            commandList, context._viewProjection);
#if defined KEYH_DEV
        _effectManager->getEffectContext()->drawDebugParticles(commandList, *_effectManager->getEmitterContext(),
            context._viewProjection, float4(0.f, 0.f, 25.f / context._swapChainDesc._width, 25.f / context._swapChainDesc._height));
#endif
    }

    void shutdown(TestContext& context) override
    {
        if (_isRegistered)
        {
            _effectManager->getEmitterContext()->unregisterEmitter(&_emitter);
            _isRegistered = false;
        }
    }

    uint32 getCommandListCount() const override
    {
        return 3;
    }

    bool usesDepthBuffer() const override { return false; }

private:
    Ptr<EffectManager> _effectManager;
    Ptr<TextureManager> _textureManager;
    Ptr<EmitterResourceManager> _emitterResourceManager;
    Ptr<ResourceHandle<EmitterData>> _emitterDataHandle;
    Emitter _emitter;
    bool _isRegistered = false;
};

int main(int argc, char* argv[])
{
    CommandLineManager& commandLineManager = CommandLineManager::getInstance();
    commandLineManager.registerCommandLines(argc, argv);
    ResourcePathManager::getInstance().initializeResourcePaths();

    RhiBackendManager rhiBackendManager;
    Ptr<IRhiInstance> rhiInstance = rhiBackendManager.createInstance();
    if (rhiInstance == nullptr || rhiInstance->initialize() == false)
        return 1;
    Ptr<IRhiDevice> rhiDevice = rhiInstance->createHighPerformanceDevice();
    if (rhiDevice == nullptr)
        return 1;
    ShaderCompiler shaderCompiler;
    RhiUploadManager uploadManager(rhiDevice.get());
    MaterialManager materialManager(rhiDevice.get(), &uploadManager);
    RhiSamplerManager samplerManager(rhiDevice.get());
    ShaderRegistryManager shaderRegistryManager(&rhiBackendManager, materialManager.getMaterialGroupManager(), &shaderCompiler);
    RhiPipelineManager rhiPipelineManager(rhiDevice.get(), materialManager.getMaterialGroupManager(), &shaderRegistryManager);

    const StaticStringA& engineResourcePath = commandLineManager.getCommandLineArgument("EngineResourcePath");
    StaticBufferA<kMaxPathLength> uiViewDirectoryBuffer;
    uiViewDirectoryBuffer.format("%s\\UI", engineResourcePath.c_str());
    Vector<StaticStringA> uiViewDirectories;
    uiViewDirectories.push_back(StaticStringA(uiViewDirectoryBuffer.getBuffer(), uiViewDirectoryBuffer.size()));
    UIViewManager uiViewManager(uiViewDirectories);
    const UIViewData* uiViewData = uiViewManager.getViewData(FlyweightStringA("BasicView"));
    if (uiViewData == nullptr)
        return 1;
    if (uiViewManager.updateLayout(FlyweightStringA("BasicView"), static_cast<float>(kWidth), static_cast<float>(kHeight)) == false)
        return 1;
    UIFontManager fontManager(rhiDevice.get(), &uploadManager);
    if (fontManager.isInitialized() == false)
        return 1;
    uploadManager.waitForUploads();

    UIRenderer uiRenderer(rhiDevice.get(), &uploadManager, &rhiPipelineManager);
    uiRenderer.setFontManager(&fontManager, samplerManager.getLinearClampSamplerIndex());
    Vector<const UIViewData*> uiViews;
    uiViews.push_back(uiViewData);


    // Select the example; the application and frame loop below are shared.
    // Ptr<ITestExample> example = makePtr<ITestExample, MeshExample>();
    // Ptr<ITestExample> example = makePtr<ITestExample, MaterialTriangleExample>();
    Ptr<ITestExample> example = makePtr<ITestExample, EffectExample>();

    HWND window = createTestWindow();
    if (window == nullptr)
        return 1;
    Ptr<IRhiCommandQueue> commandQueue = rhiDevice->createCommandQueue(ECommandQueueType::Direct);
    if (commandQueue == nullptr)
        return 1;
    RHISwapChainDesc swapChainDesc;
    swapChainDesc._windowHandle = window;
    swapChainDesc._width = kWidth;
    swapChainDesc._height = kHeight;
    Ptr<IRhiSwapChain> swapChain = rhiDevice->createSwapChain(swapChainDesc, commandQueue.get());
    if (swapChain == nullptr)
        return 1;

    Microsoft::WRL::ComPtr<ID3D12Resource> depthResource;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE nativeDsvHandle = {};
    RhiCpuDescriptorHandle depthStencilView;
    if (example->usesDepthBuffer())
    {
        ID3D12Device* nativeDevice = static_cast<D3D12Device*>(rhiDevice.get())->getNativeDevice();
        D3D12_HEAP_PROPERTIES depthHeapProperties = {};
        depthHeapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC depthResourceDesc = {};
        depthResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        depthResourceDesc.Width = swapChainDesc._width;
        depthResourceDesc.Height = swapChainDesc._height;
        depthResourceDesc.DepthOrArraySize = 1;
        depthResourceDesc.MipLevels = 1;
        depthResourceDesc.Format = DXGI_FORMAT_D32_FLOAT;
        depthResourceDesc.SampleDesc.Count = 1;
        depthResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        depthResourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        D3D12_CLEAR_VALUE depthClearValue = {};
        depthClearValue.Format = DXGI_FORMAT_D32_FLOAT;
        depthClearValue.DepthStencil.Depth = 1.0f;
        if (FAILED(nativeDevice->CreateCommittedResource(&depthHeapProperties, D3D12_HEAP_FLAG_NONE,
            &depthResourceDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&depthResource))))
            return 1;

        D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
        dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        dsvHeapDesc.NumDescriptors = 1;
        if (FAILED(nativeDevice->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap))))
            return 1;
        nativeDsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
        nativeDevice->CreateDepthStencilView(depthResource.Get(), nullptr, nativeDsvHandle);
        depthStencilView.ptr = nativeDsvHandle.ptr;
    }

    Ptr<IRhiFence> completionFence = rhiDevice->createFence(RhiFenceDesc());
    if (completionFence == nullptr)
        return 1;
    const uint32 commandListCount = example->getCommandListCount();
    Ptr<IRhiCommandPool> commandPool = rhiDevice->createCommandPool(ECommandQueueType::Direct, commandListCount);
    if (commandPool == nullptr)
        return 1;
    TestContext context;
    context._rhiDevice = rhiDevice.get();
    context._uploadManager = &uploadManager;
    context._materialManager = &materialManager;
    context._samplerManager = &samplerManager;
    context._pipelineManager = &rhiPipelineManager;
    context._swapChainDesc = swapChainDesc;
    for (uint32 i = 0; i < commandListCount; ++i)
    {
        context._commandLists[i] = commandPool->requestCommandList();
        if (context._commandLists[i] == nullptr)
            return 1;
    }
    if (example->initialize(context) == false)
    {
        example->shutdown(context);
        ::DestroyWindow(window);
        return 1;
    }

    ::ShowWindow(window, SW_SHOW);
    ::UpdateWindow(window);
    uint64 previousFrameTime = ::GetTickCount64();
    uint64 frameFenceValue = 0;
    int result = 0;
    bool isRunning = true;
    while (isRunning)
    {
        MSG message = {};
        while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                isRunning = false;
                break;
            }
            ::TranslateMessage(&message);
            ::DispatchMessageW(&message);
        }
        if (isRunning == false)
            break;
        const uint64 currentFrameTime = ::GetTickCount64();
        float deltaTime = static_cast<float>(currentFrameTime - previousFrameTime) * 0.001f;
        previousFrameTime = currentFrameTime;
        if (deltaTime > 0.1f)
            deltaTime = 0.1f;
        updateCamera(window, deltaTime);
        context._viewProjection = createViewProjectionMatrix(
            static_cast<float>(swapChainDesc._width) / static_cast<float>(swapChainDesc._height));

        if (example->update(context, deltaTime) == false)
        {
            result = 1;
            break;
        }
        // Complete the previous UI upload before using its buffer for drawing.
        uploadManager.waitForUploads();
        uiRenderer.swapBuffers();
        if (uiRenderer.uploadUIArguments(uiViews) == false)
        {
            result = 1;
            break;
        }
        uploadManager.submitUploads();
        example->recordSimulation(context, deltaTime);
        IRhiCommandList* renderCommandList = context._commandLists[commandListCount - 1];
        renderCommandList->begin();
        RhiViewport viewport;
        viewport.width = static_cast<float>(swapChainDesc._width);
        viewport.height = static_cast<float>(swapChainDesc._height);
        renderCommandList->setViewports(&viewport, 1);
        RhiRect scissorRect;
        scissorRect.right = static_cast<int32>(swapChainDesc._width);
        scissorRect.bottom = static_cast<int32>(swapChainDesc._height);
        renderCommandList->setScissorRects(&scissorRect, 1);
        renderCommandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
        const uint32 backBufferIndex = swapChain->getCurrentBackBufferIndex();
        IRhiTexture* backBuffer = swapChain->getBackBuffer(backBufferIndex);
        const RhiResourceTransition beginRender = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::Common, EResourceStateFlag::RenderTarget);
        renderCommandList->transitionResources(&beginRender, 1);
        const RhiCpuDescriptorHandle renderTargetView = swapChain->getBackBufferRenderTargetView(backBufferIndex);
        const float clearColor[4] = { 0.f, 0.f, 0.f, 1.f };
        renderCommandList->setRenderTargets(&renderTargetView, depthStencilView, 1);
        renderCommandList->clearRenderTargetView(renderTargetView, clearColor);
        if (depthStencilView.ptr != 0)
            static_cast<D3D12CommandList*>(renderCommandList)->getNativeCommandList()->ClearDepthStencilView(
                nativeDsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.f, 0, 0, nullptr);
        example->draw(context, renderCommandList);
        if (uiRenderer.draw(renderCommandList, viewport.width, viewport.height) == false)
            KEYH_ASSERT_DEV(false, "UI rendering requires a valid UIQuad pipeline and layout.");
        const RhiResourceTransition endRender = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::RenderTarget, EResourceStateFlag::Common);
        renderCommandList->transitionResources(&endRender, 1);
        renderCommandList->end();



        ++frameFenceValue;
        const IRhiCommandList* commandLists[3] = {};
        for (uint32 i = 0; i < commandListCount; ++i)
            commandLists[i] = context._commandLists[i];
        commandQueue->executeCommandLists(commandLists, commandListCount, completionFence.get(), frameFenceValue);
        completionFence->waitForSignal(kInvalidUint64);
        swapChain->present();
    }

    // Include the final Present in GPU completion before releasing frame resources.
    ++frameFenceValue;
    commandQueue->executeCommandLists(nullptr, 0, completionFence.get(), frameFenceValue);
    completionFence->waitForSignal(kInvalidUint64);
    example->shutdown(context);
    for (uint32 i = 0; i < commandListCount; ++i)
        commandPool->returnCommandList(context._commandLists[i], completionFence.get(), frameFenceValue);
    if (::IsWindow(window) != FALSE)
        ::DestroyWindow(window);
    return result;
}
