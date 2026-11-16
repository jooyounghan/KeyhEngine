#include "ShaderCompiler.h"

#include "MaterialManager.h"
#include "ShaderRegistryManager.h"

#include "RhiBackendManager.h"
#include "RhiPipelineManager.h"

#include "IRhiInstance.h"
#include "IRhiCommandQueue.h"
#include "IRhiSwapChain.h"
#include "IRhiFence.h"
#include "IRhiTexture.h"

#include "Material.h"

#include "RhiUploadManager.h"
#include "MeshManager.h"

using namespace keyh;

static const wchar_t* kTestWindowClassName = L"KeyhRhiPipelineTestWindow";

static LRESULT CALLBACK testWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_DESTROY)
    {
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(window, message, wParam, lParam);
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
    RECT windowRect = { 0, 0, 640, 480 };
    if (::AdjustWindowRect(&windowRect, windowStyle, FALSE) == FALSE)
        return nullptr;

    return ::CreateWindowExW(0, kTestWindowClassName, L"Keyh RHI Pipeline Test", windowStyle,
        CW_USEDEFAULT, CW_USEDEFAULT, windowRect.right - windowRect.left, windowRect.bottom - windowRect.top,
        nullptr, nullptr, instance, nullptr);
}

int main(int argc, char* argv[])
{
    CommandLineManager& commandLineManager = CommandLineManager::getInstance();
    commandLineManager.registerCommandLines(argc, argv);

    ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
    resourcePathManager.initializeResourcePaths();

    RhiBackendManager rhiBackendManager;
    Ptr<IRhiInstance> rhiInstance = rhiBackendManager.createInstance();
    if (rhiInstance == nullptr || rhiInstance->initialize() == false)
        return 1;

    Ptr<IRhiDevice> rhiDevice = rhiInstance->createHighPerformanceDevice();
    if (rhiDevice == nullptr)
        return 1;

    ShaderCompiler shaderCompiler;

    
	MaterialManager materialManager(rhiDevice.get());
	ShaderRegistryManager shaderRegistryManager(&rhiBackendManager, materialManager.getMaterialGroupManager(), &shaderCompiler);
	RhiPipelineManager rhiPipelineManager(
		rhiDevice.get()
		, materialManager.getMaterialGroupManager()
		, &shaderRegistryManager
	);

    const FlyweightStringA pipelineName("TestPipeline");
    const FlyweightStringA variantName1("TestMaterial_1");
    const FlyweightStringA variantName2("TestMaterial_2");

	ShaderID shaderId1 = ShaderTag::getShaderID(pipelineName, variantName1);
	ShaderID shaderId2 = ShaderTag::getShaderID(pipelineName, variantName2);

    const IRhiPipelineObject* pipelineObject1 = rhiPipelineManager.getPipelineObject(shaderId1);
    const IRhiPipelineObject* pipelineObject2 = rhiPipelineManager.getPipelineObject(shaderId2);
    if (pipelineObject1 == nullptr || pipelineObject2 == nullptr)
        return 1;

    Ptr<Material> material1 = materialManager.createMaterial(variantName1);
    Ptr<Material> material2 = materialManager.createMaterial(variantName2);
    if (material1 == nullptr || material2 == nullptr)
        return 1;

    struct Vertex
    {
        float _position[3];
        float _normal[3];
        float _texCoord[2];
    };

    const Vertex vertices[] =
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
    vertexBufferView._strideInBytes = sizeof(Vertex);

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

	RhiUploadManager uploadManager(rhiDevice.get());

    MeshManager meshResourceManager(
		rhiDevice.get(),
        &uploadManager,
        "Mesh",
        ".mesh"
    );

	FlyweightStringA meshName("Paladin_J_Nordstrom");
    MeshData* meshData = meshResourceManager.requestResource(meshName);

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
        static_cast<D3D12CommandList*>(commandList)->setGraphicsRootSignature(static_cast<D3D12Device*>(rhiDevice.get())->getCommonRootSignature());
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
        RhiResourceBarrier beginRenderBarrier = RhiResourceBarrier::transitionTexture(
            backBuffer, EResourceState::Common, EResourceState::RenderTarget);
        commandList->resourceBarrier(&beginRenderBarrier, 1);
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
        RhiResourceBarrier endRenderBarrier = RhiResourceBarrier::transitionTexture(
            backBuffer, EResourceState::RenderTarget, EResourceState::Common);
        commandList->resourceBarrier(&endRenderBarrier, 1);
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
