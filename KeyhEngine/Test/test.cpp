#include "ShaderCompiler.h"
#include "RhiPipelineManager.h"
#include "RhiBackendManager.h"
#include "IRhiInstance.h"
#include "IRhiCommandQueue.h"
#include "IRhiSwapChain.h"
#include "IRhiFence.h"
#include "IRhiTexture.h"
#include "RhiPipelineResourceLayout.h"
#include "Material.h"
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

    Vector<StaticStringA> materialDirectoryPaths;
    Vector<StaticStringA> pipelineDirectoryPaths;
#if defined KEYH_SHADER_COMPILER_ENABLED
    ShaderCompiler shaderCompiler;
    shaderCompiler.initialize();
#endif

    MaterialManager materialManager(rhiDevice.get(), &rhiBackendManager);
    materialManager.initialize();

    RhiPipelineManager rhiPipelineManager(&rhiBackendManager, &materialManager, rhiDevice.get()
#if defined KEYH_SHADER_COMPILER_ENABLED
        , &shaderCompiler
#endif
    );
	RhiPipelineResourceLayout commonPipelineResourceLayout;
	RhiPushConstantRange materialIndexPushConstantRange;
	materialIndexPushConstantRange._shaderStage = EShaderStage::All;
	materialIndexPushConstantRange._shaderRegister = 0;
	materialIndexPushConstantRange._registerSpace = 0;
	materialIndexPushConstantRange._valueCount = 1;
	commonPipelineResourceLayout.addPushConstantRange(materialIndexPushConstantRange);
	rhiPipelineManager.setPipelineResourceLayout(&commonPipelineResourceLayout);

	rhiPipelineManager.initialize();

    const FlyweightStringA pipelineName("TestPipeline");
    const FlyweightStringA variantName1("TestMaterial_1");
    const FlyweightStringA variantName2("TestMaterial_2");
    IRhiPipelineObject* pipelineObject1 = rhiPipelineManager.getPipelineObject(pipelineName, variantName1);
    IRhiPipelineObject* pipelineObject2 = rhiPipelineManager.getPipelineObject(pipelineName, variantName2);
    if (pipelineObject1 == nullptr || pipelineObject1->isValid() == false
        || pipelineObject2 == nullptr || pipelineObject2->isValid() == false)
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
        RhiResourceBarrier beginRenderBarrier = RhiResourceBarrier::transitionTexture(
            backBuffer, EResourceState::Common, EResourceState::RenderTarget);
        commandList->resourceBarrier(&beginRenderBarrier, 1);
        const RhiCpuDescriptorHandle renderTargetView = swapChain->getBackBufferRenderTargetView(backBufferIndex);
        const float clearColor[4] = { 0.08f, 0.12f, 0.2f, 1.0f };
        commandList->setRenderTargets(&renderTargetView, {}, 1);
        commandList->clearRenderTargetView(renderTargetView, clearColor);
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
