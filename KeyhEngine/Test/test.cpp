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

#include "EmitterResourceManager.h"

#include "EffectManager.h"
#include "EffectContext.h"
#include "EmitterContext.h"
#include "EmitterData.h"
#include "Emitter.h"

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

static int runMeshExample()
{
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
	ShaderRegistryManager shaderRegistryManager(&rhiBackendManager, materialManager.getMaterialGroupManager(), &shaderCompiler);
	RhiPipelineManager rhiPipelineManager(
		rhiDevice.get()
		, materialManager.getMaterialGroupManager()
		, &shaderRegistryManager
	);

    const FlyweightStringA pipelineName("MeshTestPipeline");
	const ShaderID shaderId = ShaderTag::getShaderID(pipelineName);
	const IRhiPipelineObject* pipelineObject = rhiPipelineManager.getPipelineObject(shaderId);
	if (pipelineObject == nullptr)
        return 1;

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
    Microsoft::WRL::ComPtr<ID3D12Resource> depthResource;
    if (FAILED(nativeDevice->CreateCommittedResource(&depthHeapProperties, D3D12_HEAP_FLAG_NONE,
        &depthResourceDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&depthResource))))
        return 1;

    D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
    dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvHeapDesc.NumDescriptors = 1;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap;
    if (FAILED(nativeDevice->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap))))
        return 1;
    D3D12_CPU_DESCRIPTOR_HANDLE nativeDsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
    nativeDevice->CreateDepthStencilView(depthResource.Get(), nullptr, nativeDsvHandle);
    RhiCpuDescriptorHandle depthStencilView;
    depthStencilView.ptr = nativeDsvHandle.ptr;

    RhiFenceDesc fenceDesc;
    Ptr<IRhiFence> completionFence = rhiDevice->createFence(fenceDesc);
    if (completionFence == nullptr)
        return 1;

    Ptr<IRhiCommandPool> commandPool = rhiDevice->createCommandPool(ECommandQueueType::Direct);
    if (commandPool == nullptr)
        return 1;

    IRhiCommandList* commandList = commandPool->requestCommandList();
    if (commandList == nullptr)
        return 1;

    ::ShowWindow(window, SW_SHOW);
    ::UpdateWindow(window);
    bool isRunning = true;
    uint64 frameFenceValue = 0;
	uint64 previousFrameTime = ::GetTickCount64();

    MeshResourceManager meshResourceManager(
		rhiDevice.get(),
        &uploadManager,
        "Mesh",
        ".mesh",
        &materialManager
    );

	TextureManager textureManager(
		rhiDevice.get(),
        &uploadManager,
        "",
        ".dds"
    );

	FlyweightStringA meshName("Paladin_J_Nordstrom");
    MeshData* meshData = nullptr;

    ResourceHandle<MeshData> meshDataHandle = meshResourceManager.requestResource(meshName);
    meshData = meshDataHandle.isValid() ?  meshDataHandle.get() : nullptr;

    const FlyweightStringA diffuseName("Mesh\\Texture\\Paladin_diffuse");
    const FlyweightStringA specularName("Mesh\\Texture\\Paladin_specular");
    const FlyweightStringA normalName("Mesh\\Texture\\Paladin_normal");
    ResourceHandle<TextureData> diffuseHandle = textureManager.requestResource(diffuseName);
    ResourceHandle<TextureData> specularHandle = textureManager.requestResource(specularName);
    ResourceHandle<TextureData> normalHandle = textureManager.requestResource(normalName);
    if (diffuseHandle.isValid() == false || specularHandle.isValid() == false || normalHandle.isValid() == false)
        return 1;

    uploadManager.waitForUploads();
    if (diffuseHandle.get()->isReady() == false || specularHandle.get()->isReady() == false
        || normalHandle.get()->isReady() == false || meshData->getVertexBuffers().size() < 2
        || meshData->getVertexBuffers()[0].isValid() == false
        || meshData->getVertexBuffers()[1].isValid() == false
        || meshData->getIndexBuffer().isValid() == false)
        return 1;

    RhiSamplerDesc samplerDesc;
    samplerDesc._filter = EFilterType::MinMagMipLinear;
    samplerDesc._addressU = ESamplerAddressMode::Wrap;
    samplerDesc._addressV = ESamplerAddressMode::Wrap;
    samplerDesc._addressW = ESamplerAddressMode::Wrap;
    Ptr<IRhiSampler> sampler = rhiDevice->createSampler(samplerDesc);
    if (sampler == nullptr || sampler->isValid() == false)
        return 1;

    MeshFrameData frameData;
    frameData._diffuseIndex = diffuseHandle.get()->getTextureIndex();
    frameData._specularIndex = specularHandle.get()->getTextureIndex();
    frameData._normalIndex = normalHandle.get()->getTextureIndex();
    frameData._samplerIndex = sampler->getSamplerIndex();
    if (frameData._diffuseIndex == kInvalidUint32 || frameData._specularIndex == kInvalidUint32
        || frameData._normalIndex == kInvalidUint32)
        return 1;

    RhiBufferDesc frameBufferDesc;
    frameBufferDesc._dimension = EResourceDimension::Buffer;
    frameBufferDesc._width = static_cast<uint32>(MemoryUtil::align(sizeof(MeshFrameData), kMeshFrameBufferAlignment));
    Ptr<IRhiBuffer> frameBuffer = rhiDevice->createBuffer(frameBufferDesc, EHeapType::Upload);
    if (frameBuffer == nullptr)
        return 1;
    RhiVertexBufferView vertexBufferViews[2] =
	{
		*meshData->getVertexBuffers()[0].getResourceView(),
		*meshData->getVertexBuffers()[1].getResourceView()
	};
	const RhiIndexBufferView indexBufferView = *meshData->getIndexBuffer().getResourceView();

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

        meshResourceManager.update(deltaTime);
        textureManager.update(deltaTime);

        uploadManager.submitUploads();

        commandList->begin();
        commandList->setPipeline(pipelineObject);
        frameData._viewProjection = createViewProjectionMatrix(
            static_cast<float>(swapChainDesc._width) / static_cast<float>(swapChainDesc._height));
        frameData._cameraPosition[0] = gCameraPosition._x;
        frameData._cameraPosition[1] = gCameraPosition._y;
        frameData._cameraPosition[2] = gCameraPosition._z;
        // Each previous frame has completed before this upload buffer is rewritten.
        void* frameBufferData = frameBuffer->map();
        if (frameBufferData == nullptr)
            return 1;
        memcpy(frameBufferData, &frameData, sizeof(frameData));
        frameBuffer->unmap();
        commandList->setPipelineResourceBuffer(1, frameBuffer.get());
        RhiViewport viewport;
        viewport.width = static_cast<float>(swapChainDesc._width);
        viewport.height = static_cast<float>(swapChainDesc._height);
        commandList->setViewports(&viewport, 1);
        RhiRect scissorRect;
        scissorRect.right = static_cast<int32>(swapChainDesc._width);
        scissorRect.bottom = static_cast<int32>(swapChainDesc._height);
        commandList->setScissorRects(&scissorRect, 1);
        commandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
        commandList->setVertexBuffers(vertexBufferViews, 0, 2);
        commandList->setIndexBuffer(&indexBufferView);

        const uint32 backBufferIndex = swapChain->getCurrentBackBufferIndex();
        IRhiTexture* backBuffer = swapChain->getBackBuffer(backBufferIndex);
        RhiResourceTransition beginRenderTransition = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::Common, EResourceStateFlag::RenderTarget);
        commandList->transitionResources(&beginRenderTransition, 1);
        const RhiCpuDescriptorHandle renderTargetView = swapChain->getBackBufferRenderTargetView(backBufferIndex);
        const float clearColor[4] = { 0.f, 0.f, 0.f, 1.0f };
        commandList->setRenderTargets(&renderTargetView, depthStencilView, 1);
        commandList->clearRenderTargetView(renderTargetView, clearColor);
        static_cast<D3D12CommandList*>(commandList)->getNativeCommandList()->ClearDepthStencilView(
            nativeDsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
        commandList->drawIndexedInstanced(meshData->getIndexCount(), 1, 0, 0, 0);
        RhiResourceTransition endRenderTransition = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::RenderTarget, EResourceStateFlag::Common);
        commandList->transitionResources(&endRenderTransition, 1);
        commandList->end();

        ++frameFenceValue;
        const IRhiCommandList* commandLists[] = { commandList };
        commandQueue->executeCommandLists(commandLists, 1, completionFence.get(), frameFenceValue);
        completionFence->waitForSignal(kInvalidUint64);
        swapChain->present();
    }

    commandPool->returnCommandList(commandList, completionFence.get(), frameFenceValue);
    if (::IsWindow(window) != FALSE)
        ::DestroyWindow(window);

    return 0;
}

static int runMaterialTriangleExample()
{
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
	ShaderRegistryManager shaderRegistryManager(&rhiBackendManager, materialManager.getMaterialGroupManager(), &shaderCompiler);
	RhiPipelineManager rhiPipelineManager(
		rhiDevice.get()
		, materialManager.getMaterialGroupManager()
		, &shaderRegistryManager
	);

    const FlyweightStringA pipelineName("TestPipeline");
    const FlyweightStringA materialName1("TestMaterial_1");
    const FlyweightStringA materialName2("TestMaterial_2");

	const ShaderID shaderId1 = ShaderTag::getShaderID(pipelineName, materialName1);
	const ShaderID shaderId2 = ShaderTag::getShaderID(pipelineName, materialName2);

    const IRhiPipelineObject* pipelineObject1 = rhiPipelineManager.getPipelineObject(shaderId1);
    const IRhiPipelineObject* pipelineObject2 = rhiPipelineManager.getPipelineObject(shaderId2);
    if (pipelineObject1 == nullptr || pipelineObject2 == nullptr)
        return 1;

    Ptr<Material> material1 = materialManager.createMaterial(materialName1);
    Ptr<Material> material2 = materialManager.createMaterial(materialName2);
    if (material1 == nullptr || material2 == nullptr)
        return 1;

    if (materialManager.initializeMaterialGpuData(material1.get()) == false
        || materialManager.initializeMaterialGpuData(material2.get()) == false)
        return 1;

    uploadManager.waitForUploads();

    struct TriangleVertex
    {
        float _position[3];
        float _normal[3];
        float _texCoord[2];
    };

    const TriangleVertex vertices[] =
    {
        { {  0.0f,  0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.5f, 0.0f } },
        { {  0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 1.0f } },
        { { -0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f } }
    };
    const uint16 indices[] = { 0, 1, 2 };

    RhiBufferDesc vertexBufferDesc;
    vertexBufferDesc._width = static_cast<uint32>(sizeof(vertices));
    vertexBufferDesc._dimension = EResourceDimension::Buffer;
    Ptr<IRhiBuffer> vertexBuffer = rhiDevice->createBuffer(vertexBufferDesc, EHeapType::Upload);
    if (vertexBuffer == nullptr)
        return 1;
    void* vertexBufferData = vertexBuffer->map();
    if (vertexBufferData == nullptr)
        return 1;
    memcpy(vertexBufferData, vertices, sizeof(vertices));
    vertexBuffer->unmap();

    RhiBufferDesc indexBufferDesc;
    indexBufferDesc._width = static_cast<uint32>(sizeof(indices));
    indexBufferDesc._dimension = EResourceDimension::Buffer;
    Ptr<IRhiBuffer> indexBuffer = rhiDevice->createBuffer(indexBufferDesc, EHeapType::Upload);
    if (indexBuffer == nullptr)
        return 1;
    void* indexBufferData = indexBuffer->map();
    if (indexBufferData == nullptr)
        return 1;
    memcpy(indexBufferData, indices, sizeof(indices));
    indexBuffer->unmap();

    RhiVertexBufferView vertexBufferView;
    vertexBufferView._buffer = vertexBuffer.get();
    vertexBufferView._sizeInBytes = static_cast<uint32>(sizeof(vertices));
    vertexBufferView._strideInBytes = sizeof(TriangleVertex);

    RhiIndexBufferView indexBufferView;
    indexBufferView._buffer = indexBuffer.get();
    indexBufferView._sizeInBytes = static_cast<uint32>(sizeof(indices));
    indexBufferView._format = EIndexFormat::UInt16;

    HWND window = createTestWindow();
    if (window == nullptr)
        return 1;

    Ptr<IRhiCommandQueue> commandQueue = rhiDevice->createCommandQueue(ECommandQueueType::Direct);
    if (commandQueue == nullptr)
        return 1;

    RHISwapChainDesc swapChainDesc;
    swapChainDesc._windowHandle = window;
    swapChainDesc._width = 640;
    swapChainDesc._height = 480;
    Ptr<IRhiSwapChain> swapChain = rhiDevice->createSwapChain(swapChainDesc, commandQueue.get());
    if (swapChain == nullptr)
        return 1;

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
    Microsoft::WRL::ComPtr<ID3D12Resource> depthResource;
    if (FAILED(nativeDevice->CreateCommittedResource(&depthHeapProperties, D3D12_HEAP_FLAG_NONE,
        &depthResourceDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&depthResource))))
        return 1;

    D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
    dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvHeapDesc.NumDescriptors = 1;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap;
    if (FAILED(nativeDevice->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap))))
        return 1;
    D3D12_CPU_DESCRIPTOR_HANDLE nativeDsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
    nativeDevice->CreateDepthStencilView(depthResource.Get(), nullptr, nativeDsvHandle);
    RhiCpuDescriptorHandle depthStencilView;
    depthStencilView.ptr = nativeDsvHandle.ptr;

    RhiFenceDesc fenceDesc;
    Ptr<IRhiFence> completionFence = rhiDevice->createFence(fenceDesc);
    if (completionFence == nullptr)
        return 1;

    Ptr<IRhiCommandPool> commandPool = rhiDevice->createCommandPool(ECommandQueueType::Direct);
    if (commandPool == nullptr)
        return 1;

    IRhiCommandList* commandList = commandPool->requestCommandList();
    if (commandList == nullptr)
        return 1;

    ::ShowWindow(window, SW_SHOW);
    ::UpdateWindow(window);
    bool isRunning = true;
    uint64 frameFenceValue = 0;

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

		uploadManager.submitUploads();

        commandList->begin();
        commandList->setPipeline(pipelineObject1);
        RhiViewport viewport;
        viewport.width = static_cast<float>(swapChainDesc._width);
        viewport.height = static_cast<float>(swapChainDesc._height);
        commandList->setViewports(&viewport, 1);
        RhiRect scissorRect;
        scissorRect.right = static_cast<int32>(swapChainDesc._width);
        scissorRect.bottom = static_cast<int32>(swapChainDesc._height);
        commandList->setScissorRects(&scissorRect, 1);
        commandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
        commandList->setVertexBuffers(&vertexBufferView, 0, 1);
        commandList->setIndexBuffer(&indexBufferView);
        const uint32 materialIndex = material1->getMaterialIndex();
        commandList->setPushConstants(0, &materialIndex, sizeof(materialIndex));
        const uint32 backBufferIndex = swapChain->getCurrentBackBufferIndex();
        IRhiTexture* backBuffer = swapChain->getBackBuffer(backBufferIndex);
        RhiResourceTransition beginRenderTransition = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::Common, EResourceStateFlag::RenderTarget);
        commandList->transitionResources(&beginRenderTransition, 1);
        const RhiCpuDescriptorHandle renderTargetView = swapChain->getBackBufferRenderTargetView(backBufferIndex);
        const float clearColor[4] = { 0.f, 0.f, 0.f, 1.0f };
        commandList->setRenderTargets(&renderTargetView, depthStencilView, 1);
        commandList->clearRenderTargetView(renderTargetView, clearColor);
        static_cast<D3D12CommandList*>(commandList)->getNativeCommandList()->ClearDepthStencilView(
            nativeDsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
        commandList->drawIndexedInstanced(3, 1, 0, 0, 0);
        commandList->setPipeline(pipelineObject2);
        const uint32 materialIndex2 = material2->getMaterialIndex();
        commandList->setPushConstants(0, &materialIndex2, sizeof(materialIndex2));
        commandList->drawIndexedInstanced(3, 1, 0, 0, 0);
        RhiResourceTransition endRenderTransition = RhiResourceTransition::transitionTexture(
            backBuffer, EResourceStateFlag::RenderTarget, EResourceStateFlag::Common);
        commandList->transitionResources(&endRenderTransition, 1);
        commandList->end();

        ++frameFenceValue;
        const IRhiCommandList* commandLists[] = { commandList };
        commandQueue->executeCommandLists(commandLists, 1, completionFence.get(), frameFenceValue);
        completionFence->waitForSignal(kInvalidUint64);
        swapChain->present();
    }

    commandPool->returnCommandList(commandList, completionFence.get(), frameFenceValue);
    if (::IsWindow(window) != FALSE)
        ::DestroyWindow(window);

    return 0;
}

static int runEffectExample()
{
    RhiBackendManager rhiBackendManager;
    Ptr<IRhiInstance> rhiInstance = rhiBackendManager.createInstance();
    if (rhiInstance == nullptr || rhiInstance->initialize() == false)
        return 1;
    Ptr<IRhiDevice> rhiDevice = rhiInstance->createHighPerformanceDevice();
    if (rhiDevice == nullptr)
        return 1;

    RhiUploadManager uploadManager(rhiDevice.get());

    ShaderCompiler shaderCompiler;
    MaterialManager materialManager(rhiDevice.get(), &uploadManager);
    ShaderRegistryManager shaderRegistryManager(&rhiBackendManager, materialManager.getMaterialGroupManager(), &shaderCompiler);
    RhiPipelineManager rhiPipelineManager(
        rhiDevice.get()
        , materialManager.getMaterialGroupManager()
        , &shaderRegistryManager
    );

    HWND window = createTestWindow();
    if (window == nullptr)
        return 1;

    Ptr<IRhiCommandQueue> commandQueue = rhiDevice->createCommandQueue(ECommandQueueType::Direct);
    if (commandQueue == nullptr)
        return 1;

    RHISwapChainDesc swapChainDesc;
    swapChainDesc._windowHandle = window;
    swapChainDesc._width = 640;
    swapChainDesc._height = 480;
    Ptr<IRhiSwapChain> swapChain = rhiDevice->createSwapChain(swapChainDesc, commandQueue.get());
    if (swapChain == nullptr)
        return 1;

    RhiFenceDesc fenceDesc;
    Ptr<IRhiFence> completionFence = rhiDevice->createFence(fenceDesc);
    if (completionFence == nullptr)
        return 1;

    Ptr<IRhiCommandPool> commandPool = rhiDevice->createCommandPool(ECommandQueueType::Direct);
    if (commandPool == nullptr)
        return 1;

    IRhiCommandList* commandList = commandPool->requestCommandList();
    if (commandList == nullptr)
        return 1;

    EffectManager effectManager(rhiDevice.get(), &uploadManager, &rhiPipelineManager);
    EffectContext* effectContext = effectManager.getEffectContext();
	EmitterContext* emitterContext = effectManager.getEmitterContext();

    EmitterResourceManager emitterResourceManager(
        rhiDevice.get(),
        "Effect\\Emitter",
        ".emitter",
        &materialManager
    );

    ResourceHandle<EmitterData> emitterDataHandle = emitterResourceManager.requestResource("TestEmitter");

    Emitter emitter;
    emitter.initialize(emitterDataHandle.get());

    emitterContext->registerEmitter(&emitter);

    ::ShowWindow(window, SW_SHOW);
    ::UpdateWindow(window);
    bool isRunning = true;
    uint64 frameFenceValue = 0;

    uint64 previousFrameTime = ::GetTickCount64();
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

        emitter.update(deltaTime);

        emitterContext->swapBuffers();
        emitterContext->updateEmitterBuffer();
        uploadManager.submitUploads();
        uploadManager.waitForUploads();
        emitterContext->updateParticleBlockGpu(commandList);

        ++frameFenceValue;
        const IRhiCommandList* commandLists[] = { commandList };
        commandQueue->executeCommandLists(commandLists, 1, completionFence.get(), frameFenceValue);
        completionFence->waitForSignal(kInvalidUint64);
        swapChain->present();
    }

    commandPool->returnCommandList(commandList, completionFence.get(), frameFenceValue);
    if (::IsWindow(window) != FALSE)
        ::DestroyWindow(window);

    return 0;
}

int main(int argc, char* argv[])
{
    CommandLineManager& commandLineManager = CommandLineManager::getInstance();
    commandLineManager.registerCommandLines(argc, argv);

    ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
    resourcePathManager.initializeResourcePaths();

    //return runMeshExample();
    return runMaterialTriangleExample();
	//return runEffectExample();
}
