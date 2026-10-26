#include "ShaderCompiler.h"
#include "RhiPipelineManager.h"
#include "RhiBackendManager.h"
#include "IRhiInstance.h"
#include "IRhiCommandQueue.h"
#include "IRhiSwapChain.h"
#include "IRhiFence.h"
#include "IRhiTexture.h"
#include "RhiPipelineResourceLayout.h"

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
	RhiPipelineResourceBinding commonUniformBinding;
	commonUniformBinding._descriptorType = EDescriptorType::UniformBuffer;
	commonUniformBinding._shaderStage = EShaderStage::Vertex;
	commonUniformBinding._shaderRegister = 0;
	commonUniformBinding._registerSpace = 0;
	commonUniformBinding._bindCount = 1;
	commonPipelineResourceLayout.addBinding(commonUniformBinding);
	rhiPipelineManager.setPipelineResourceLayout(&commonPipelineResourceLayout);

	rhiPipelineManager.initialize();

    const FlyweightStringA pipelineName("TestPipeline");
    const FlyweightStringA variantName("TestMaterial_1");
    IRhiPipelineObject* pipelineObject = rhiPipelineManager.getPipelineObject(pipelineName, variantName);
    if (pipelineObject == nullptr || pipelineObject->isValid() == false)
        return 1;

    Ptr<Material> material = materialManager.createMaterial(variantName);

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
        commandList->setPipeline(pipelineObject);
        const uint32 backBufferIndex = swapChain->getCurrentBackBufferIndex();
        IRhiTexture* backBuffer = swapChain->getBackBuffer(backBufferIndex);
        RhiResourceBarrier beginRenderBarrier = RhiResourceBarrier::transitionTexture(
            backBuffer, EResourceState::Common, EResourceState::RenderTarget);
        commandList->resourceBarrier(&beginRenderBarrier, 1);
        const RhiCpuDescriptorHandle renderTargetView = swapChain->getBackBufferRenderTargetView(backBufferIndex);
        const float clearColor[4] = { 0.08f, 0.12f, 0.2f, 1.0f };
        commandList->setRenderTargets(&renderTargetView, {}, 1);
        commandList->clearRenderTargetView(renderTargetView, clearColor);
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
