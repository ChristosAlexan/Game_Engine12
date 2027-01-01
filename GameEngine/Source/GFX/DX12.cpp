
#define INITGUID


#include <Streamline/sl.h>
#include <Streamline/sl_dlss.h>
#include <Streamline/sl_dlss_d.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <cstdio>

#include <d3d12.h>
#include "DX12.h"
#include <stdexcept>
#include "ErrorLogger.h"
#include "GFX_MACROS.h"
#include "DX12_Data.h"
#include "MeshData.h"


#ifdef _DEBUG
// Pretty-print a state object tree.
inline void PrintStateObjectDesc(const D3D12_STATE_OBJECT_DESC* desc)
{
    std::wstringstream wstr;
    wstr << L"\n";
    wstr << L"--------------------------------------------------------------------\n";
    wstr << L"| D3D12 State Object 0x" << static_cast<const void*>(desc) << L": ";
    if (desc->Type == D3D12_STATE_OBJECT_TYPE_COLLECTION) wstr << L"Collection\n";
    if (desc->Type == D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE) wstr << L"Raytracing Pipeline\n";

    auto ExportTree = [](UINT depth, UINT numExports, const D3D12_EXPORT_DESC* exports)
        {
            std::wostringstream woss;
            for (UINT i = 0; i < numExports; i++)
            {
                woss << L"|";
                if (depth > 0)
                {
                    for (UINT j = 0; j < 2 * depth - 1; j++) woss << L" ";
                }
                woss << L" [" << i << L"]: ";
                if (exports[i].ExportToRename) woss << exports[i].ExportToRename << L" --> ";
                woss << exports[i].Name << L"\n";
            }
            return woss.str();
        };

    for (UINT i = 0; i < desc->NumSubobjects; i++)
    {
        wstr << L"| [" << i << L"]: ";
        switch (desc->pSubobjects[i].Type)
        {
        case D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE:
            wstr << L"Global Root Signature 0x" << desc->pSubobjects[i].pDesc << L"\n";
            break;
        case D3D12_STATE_SUBOBJECT_TYPE_LOCAL_ROOT_SIGNATURE:
            wstr << L"Local Root Signature 0x" << desc->pSubobjects[i].pDesc << L"\n";
            break;
        case D3D12_STATE_SUBOBJECT_TYPE_NODE_MASK:
            wstr << L"Node Mask: 0x" << std::hex << std::setfill(L'0') << std::setw(8) << *static_cast<const UINT*>(desc->pSubobjects[i].pDesc) << std::setw(0) << std::dec << L"\n";
            break;
        case D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY:
        {
            wstr << L"DXIL Library 0x";
            auto lib = static_cast<const D3D12_DXIL_LIBRARY_DESC*>(desc->pSubobjects[i].pDesc);
            wstr << lib->DXILLibrary.pShaderBytecode << L", " << lib->DXILLibrary.BytecodeLength << L" bytes\n";
            wstr << ExportTree(1, lib->NumExports, lib->pExports);
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_EXISTING_COLLECTION:
        {
            wstr << L"Existing Library 0x";
            auto collection = static_cast<const D3D12_EXISTING_COLLECTION_DESC*>(desc->pSubobjects[i].pDesc);
            wstr << collection->pExistingCollection << L"\n";
            wstr << ExportTree(1, collection->NumExports, collection->pExports);
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_SUBOBJECT_TO_EXPORTS_ASSOCIATION:
        {
            wstr << L"Subobject to Exports Association (Subobject [";
            auto association = static_cast<const D3D12_SUBOBJECT_TO_EXPORTS_ASSOCIATION*>(desc->pSubobjects[i].pDesc);
            UINT index = static_cast<UINT>(association->pSubobjectToAssociate - desc->pSubobjects);
            wstr << index << L"])\n";
            for (UINT j = 0; j < association->NumExports; j++)
            {
                wstr << L"|  [" << j << L"]: " << association->pExports[j] << L"\n";
            }
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_DXIL_SUBOBJECT_TO_EXPORTS_ASSOCIATION:
        {
            wstr << L"DXIL Subobjects to Exports Association (";
            auto association = static_cast<const D3D12_DXIL_SUBOBJECT_TO_EXPORTS_ASSOCIATION*>(desc->pSubobjects[i].pDesc);
            wstr << association->SubobjectToAssociate << L")\n";
            for (UINT j = 0; j < association->NumExports; j++)
            {
                wstr << L"|  [" << j << L"]: " << association->pExports[j] << L"\n";
            }
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG:
        {
            wstr << L"Raytracing Shader Config\n";
            auto config = static_cast<const D3D12_RAYTRACING_SHADER_CONFIG*>(desc->pSubobjects[i].pDesc);
            wstr << L"|  [0]: Max Payload Size: " << config->MaxPayloadSizeInBytes << L" bytes\n";
            wstr << L"|  [1]: Max Attribute Size: " << config->MaxAttributeSizeInBytes << L" bytes\n";
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG:
        {
            wstr << L"Raytracing Pipeline Config\n";
            auto config = static_cast<const D3D12_RAYTRACING_PIPELINE_CONFIG*>(desc->pSubobjects[i].pDesc);
            wstr << L"|  [0]: Max Recursion Depth: " << config->MaxTraceRecursionDepth << L"\n";
            break;
        }
        case D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP:
        {
            wstr << L"Hit Group (";
            auto hitGroup = static_cast<const D3D12_HIT_GROUP_DESC*>(desc->pSubobjects[i].pDesc);
            wstr << (hitGroup->HitGroupExport ? hitGroup->HitGroupExport : L"[none]") << L")\n";
            wstr << L"|  [0]: Any Hit Import: " << (hitGroup->AnyHitShaderImport ? hitGroup->AnyHitShaderImport : L"[none]") << L"\n";
            wstr << L"|  [1]: Closest Hit Import: " << (hitGroup->ClosestHitShaderImport ? hitGroup->ClosestHitShaderImport : L"[none]") << L"\n";
            wstr << L"|  [2]: Intersection Import: " << (hitGroup->IntersectionShaderImport ? hitGroup->IntersectionShaderImport : L"[none]") << L"\n";
            break;
        }
        }
        wstr << L"|--------------------------------------------------------------------\n";
    }
    wstr << L"\n";
    OutputDebugStringW(wstr.str().c_str());
}
#endif // DEBUG


DX12::DX12()
{
    timer.Start();
    m_vsync = 0;
}

DX12::~DX12()
{
    // Wait for the gpu to release the resources
    WaitForGPU(commandQueue.Get(), fence.Get(), fenceEvent, fenceValue);
    m_rayTracedShadows.m_sbtBuffer.Reset();
    m_rayTracedShadows.m_sbtUploadBuffer.Reset();
    m_rayTracedReflections.m_sbtBuffer.Reset();
    m_rayTracedReflections.m_sbtUploadBuffer.Reset();
    m_rayTracedAO.m_sbtUploadBuffer.Reset();
    swapChain.Reset();
    commandQueue.Reset();
    fence.Reset();
    device.Reset();
}

uint32_t DX12::GetScreenWidth()
{
    return m_screenWidth;
}

uint32_t DX12::GetScreenHeight()
{
    return m_screenHeight;
}

uint32_t DX12::GetRenderWidth()
{
    return m_renderWidth;
}

uint32_t DX12::GetRenderHeight()
{
    return m_renderHeight;
}

// NVIDIA Streamline initialization pipeline
bool DX12::InitStreamline()
{
    m_dlssUpscaleMode = DLSS_UPSCALE_MODE::DLSS_QUALITY;
    static const sl::Feature features[] = { sl::kFeatureDLSS, sl::kFeatureDLSS_RR };

    sl::Preferences pref{};
    pref.showConsole = true;
    pref.logLevel = sl::LogLevel::eDefault;
    pref.featuresToLoad = features;
    pref.numFeaturesToLoad = _countof(features);
    pref.renderAPI = sl::RenderAPI::eD3D12;
    pref.engine = sl::EngineType::eCustom;
    pref.engineVersion = "1.0";
    pref.projectId = "a0f57b54-1daf-4934-90ae-c4035c19df04";
    pref.flags |= sl::PreferenceFlags::eUseFrameBasedResourceTagging;

    const sl::Result res = slInit(pref);

    char msg[64];
    sprintf_s(msg, "slInit: %d\n", static_cast<int>(res));
    OutputDebugStringA(msg);

    return res == sl::Result::eOk;
}

Microsoft::WRL::ComPtr<ID3D12Resource> DX12::CreateRaytracingInstanceUploadBuffer(UINT64 size, const void* initData)
{
    Microsoft::WRL::ComPtr<ID3D12Resource> buffer;
    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(size);

    HRESULT hr = device->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&buffer)
    );
    COM_ERROR_IF_FAILED(hr, "Failed to create Committed Resource!");

    // Copy data directly
    void* mapped = nullptr;
    buffer->Map(0, nullptr, &mapped);
    memcpy(mapped, initData, size);
    buffer->Unmap(0, nullptr);

    return buffer;
}

Microsoft::WRL::ComPtr<ID3D12Resource> DX12::CreateRayTracingBuffer(UINT64 size, D3D12_RESOURCE_STATES initialState)
{
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc = { 1, 0 };
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    Microsoft::WRL::ComPtr<ID3D12Resource> buffer;
    HRESULT hr = device->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &desc,
        initialState,
        nullptr,
        IID_PPV_ARGS(&buffer)
    );

    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to create UAV buffer");
    }

    return buffer;
}

void DX12::WaitForGPU(ID3D12CommandQueue* commandQueue, ID3D12Fence* fence, HANDLE fenceEvent, UINT64& fenceValue)
{
    const UINT64 fenceSignal = ++fenceValue;
    commandQueue->Signal(fence, fenceSignal);

    if (fence->GetCompletedValue() < fenceSignal)
    {
        fence->SetEventOnCompletion(fenceSignal, fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }
}

void DX12::ResetCommands()
{
    // Reset command list before issuing GPU uploads
    commandAllocator->Reset();
    ResetCommandList();
}

void DX12::ResetCommandList()
{
    commandList->Reset(commandAllocator.Get(), nullptr);
}
void DX12::SubmitCommand()
{
    HRESULT hr;
    // Finish and execute upload
    hr = commandList->Close();
    COM_ERROR_IF_FAILED(hr, "Failed to close command list!");

    ID3D12CommandList* commandLists[] = { commandList.Get() };
    commandQueue->ExecuteCommandLists(_countof(commandLists), commandLists);
    const UINT64 currentFence = fenceValue;

    // Ensure upload completes before rendering
    WaitForGPU(commandQueue.Get(), fence.Get(), fenceEvent, fenceValue);
}

void DX12::InitDescAllocator(ID3D12DescriptorHeap* heap)
{
    m_descAllocator = std::make_unique<DescriptorAllocator>(device.Get(), heap, 512, true);
}

ID3D12CommandQueue* DX12::GetCommandQueue() const
{
    return commandQueue.Get();
}

ID3D12Device5* DX12::GetDevice() const
{
    return device.Get();
}

ID3D12GraphicsCommandList5* DX12::GetCmdList() const
{
    return commandList.Get();
}

ID3D12CommandAllocator* DX12::GetCommandAllocator() const
{
    return commandAllocator.Get();
}

ID3D12DescriptorHeap* DX12::GetRtvHeap() const
{
    return rtvHeap.Get();
}

ID3D12DescriptorHeap* DX12::GetSharedSrvHeap() const
{
    return sharedSrvHeap.Get();
}

DescriptorAllocator* DX12::GetDescriptorAllocator() const
{
    return m_descAllocator.get();
}

ID3D12RootSignature* DX12::GetRasterRootSignature() const
{
    return m_rasterRootSignature.Get();
}

ID3D12RootSignature* DX12::GetGlobalRaytracingRootSignature() const
{
    return m_globalRaytracingRootSignature.Get();
}

ID3D12RootSignature* DX12::GetLocalRaytracingRootSignature() const
{
    return m_localRaytracingRootSignature.Get();
}

ID3D12RootSignature* DX12::GetComputeRootSignature() const
{
    return m_computeRootSignature.Get();
}

ID3D12CommandSignature* DX12::GetCommandSignature() const
{
    return m_commandSignature.Get();
}

void DX12::DispatchRaytracing(D3D12_DISPATCH_RAYS_DESC& dispatchDesc)
{
    commandList->DispatchRays(&dispatchDesc);
}

ECS::rayTracingResources& DX12::GetRayTracedShadowsResources()
{
    return m_rayTracedShadows;
}

ECS::rayTracingResources& DX12::GetRayTracedReflectionsResources()
{
    return m_rayTracedReflections;
}

ECS::rayTracingResources& DX12::GetRayTracedAOResources()
{
    return m_rayTracedAO;
}

void DX12::Initialize(HWND hwnd, const int width, const int height)
{
    m_screenWidth = width;
    m_screenHeight = height;
    m_renderWidth = width;     // default for TAA / FXAA
    m_renderHeight = height;

	InitStreamline();

    CreateDeviceAndFactory();

    if (m_aaMethod == AA_DLSS)
    {
        switch (m_dlssUpscaleMode)
        {
            case DLSS_UPSCALE_MODE::DLAA:                   m_dlssMode = sl::DLSSMode::eDLAA; break;
            case DLSS_UPSCALE_MODE::DLSS_QUALITY:           m_dlssMode = sl::DLSSMode::eMaxQuality; break;
            case DLSS_UPSCALE_MODE::DLSS_BALANCED:          m_dlssMode = sl::DLSSMode::eBalanced; break;
            case DLSS_UPSCALE_MODE::DLSS_PERFORMANCE:       m_dlssMode = sl::DLSSMode::eMaxPerformance; break;
            case DLSS_UPSCALE_MODE::DLSS_ULTRA_PERFORMANCE: m_dlssMode = sl::DLSSMode::eUltraPerformance; break;
        }

        sl::DLSSOptions opt{};
        opt.mode = m_dlssMode;
        opt.outputWidth = m_screenWidth;
        opt.outputHeight = m_screenHeight;

        sl::DLSSOptimalSettings settings{};
        if (slDLSSGetOptimalSettings(opt, settings) == sl::Result::eOk)
        {
            m_renderWidth = settings.optimalRenderWidth;
            m_renderHeight = settings.optimalRenderHeight;
        }
        else
            OutputDebugStringA("DLSS optimal settings query failed\n");
    }

    CreateCommandObjects();
    CreateSwapChainAndRTVs(hwnd, width, height);              // window size
    CreateFenceAndSyncObjects();
    CreateDescriptorHeaps();
    CreateDepthStencilBuffer(m_renderWidth, m_renderHeight);  // render size
    CreateSamplerStates();
    InitializeBuffers();
    InitializeShaders();
    InitDescAllocator(sharedSrvHeap.Get());
    CreateIndirectPipeline();

    ResetCommands();
}

void DX12::CreateDeviceAndFactory()
{
    HRESULT hr;

#ifdef _DEBUG
    {
        Microsoft::WRL::ComPtr<ID3D12Debug1> debugController;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
        {
            debugController->EnableDebugLayer();

#ifdef ENABLE_GPU_BASED_VALIDATION
            debugController->SetEnableGPUBasedValidation(TRUE);
#endif
        }
    }
    UINT dxgiFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#else
    UINT dxgiFactoryFlags = 0;
#endif

    CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&factory));
    
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory6;
    hr = factory.As(&factory6);
    COM_ERROR_IF_FAILED(hr, "Failed to query IDXGIFactory6");

    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
    for (UINT adapterIndex = 0;
        DXGI_ERROR_NOT_FOUND != factory6->EnumAdapterByGpuPreference(
            adapterIndex,
            DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
            IID_PPV_ARGS(&adapter));
        ++adapterIndex)
    {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
        {
            continue; // skip software adapters
        }

#ifdef _DEBUG
        std::wstring adapterName(desc.Description);
        OutputDebugStringW((L"Trying adapter: " + adapterName + L"\n").c_str());
#endif

        hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&device));
        if (SUCCEEDED(hr))
        {
            sl::Result res = slSetD3DDevice(device.Get());
            if (res != sl::Result::eOk)
                OutputDebugStringA("slSetD3DDevice failed\n");

            break;
        }
    }
    COM_ERROR_IF_FAILED(hr, "Failed to create device");

    // Check for ray tracing compatibility
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 featureSupportData = {};
    device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &featureSupportData, sizeof(featureSupportData));
    if (featureSupportData.RaytracingTier < D3D12_RAYTRACING_TIER_1_0)
    {
        throw std::runtime_error("Raytracing not supported on this device.");
    }
}

void DX12::CreateCommandObjects()
{
    // --- Create Command Queue ---
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.NodeMask = 0;

    HRESULT hr = device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue));
    COM_ERROR_IF_FAILED(hr, "Failed to create command queue");

    // --- Create Command Allocator ---
    hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator));
    COM_ERROR_IF_FAILED(hr, "Failed to create command allocator");

    // --- Create Command List ---
    hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList));
    COM_ERROR_IF_FAILED(hr, "Failed to create command list");

    commandList->Close();
}

void DX12::CreateSwapChainAndRTVs(HWND& hwnd, const int width, const int height)
{
    // --- Create RTV Descriptor Heap ---
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
    rtvHeapDesc.NumDescriptors = 2;
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    HRESULT hr = device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&rtvHeap));
    COM_ERROR_IF_FAILED(hr, "Failed to create RTV descriptor heap");

    rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    // --- Create Swap Chain ---
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
    swapChainDesc.BufferCount = 2;
    swapChainDesc.Width = width;
    swapChainDesc.Height = height;
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

    Microsoft::WRL::ComPtr<IDXGISwapChain1> tempSwapChain;
    hr = factory->CreateSwapChainForHwnd(commandQueue.Get(), hwnd, &swapChainDesc, nullptr, nullptr, &tempSwapChain);
    COM_ERROR_IF_FAILED(hr, "Failed to create swap chain");

    tempSwapChain.As(&swapChain);
    frameIndex = swapChain->GetCurrentBackBufferIndex();

    UINT support = 0;
    if (SUCCEEDED(swapChain->CheckColorSpaceSupport(DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709, &support)) &&
        (support & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT))
    {
        swapChain->SetColorSpace1(DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709);
    }

    // --- Create Render Target Views ---
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart());
    for (UINT i = 0; i < 2; ++i) {
        swapChain->GetBuffer(i, IID_PPV_ARGS(&renderTargets[i]));
        device->CreateRenderTargetView(renderTargets[i].Get(), nullptr, rtvHandle);
        rtvHandle.Offset(1, rtvDescriptorSize);
    }

}

void DX12::CreateFenceAndSyncObjects()
{
    HRESULT hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    COM_ERROR_IF_FAILED(hr, "Failed to create fence");

    fenceValue = 1;

    fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (fenceEvent == nullptr) {
        COM_ERROR_IF_FAILED(hr, "Failed to create fence event");
    }
}

void DX12::CreateSamplerStates()
{
    samplerDesc = CD3DX12_STATIC_SAMPLER_DESC();
    samplerDesc.ShaderRegister = 0;
    samplerDesc.RegisterSpace = 0;
    samplerDesc.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    samplerDesc.Filter = D3D12_FILTER_ANISOTROPIC;
    samplerDesc.MaxAnisotropy = D3D12_REQ_MAXANISOTROPY;
    samplerDesc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MinLOD = 0;
    samplerDesc.MaxLOD = D3D12_FLOAT32_MAX;
}

void DX12::CreateRootSignature(CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC& rootSigDesc, Microsoft::WRL::ComPtr<ID3D12RootSignature>& rootSignature)
{
    // Serialize
    Microsoft::WRL::ComPtr<ID3DBlob> serializedRootSig = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC versionedDesc;

    HRESULT hr = D3D12SerializeVersionedRootSignature(
        &rootSigDesc,
        &serializedRootSig,
        &errorBlob
    );
    if (FAILED(hr)) {
        OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        COM_ERROR_IF_FAILED(hr, "Failed to serialize root signature");
    }

    // Create
    hr = device->CreateRootSignature(
        0,
        serializedRootSig->GetBufferPointer(),
        serializedRootSig->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature)
    );
    COM_ERROR_IF_FAILED(hr, "Failed to create root signature");
}

void DX12::CreateDescriptorHeaps()
{
    HRESULT hr;
    // --- Create SRV Descriptor Heap ---
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = 512;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&sharedSrvHeap));
    COM_ERROR_IF_FAILED(hr, "Failed to create srv descriptor heap");

    // --- Create DSV Descriptor Heap ---
    heapDesc.NumDescriptors = 1;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap));
    COM_ERROR_IF_FAILED(hr, "Failed to create dsv descriptor heap");
}

void DX12::InitializeShaders()
{
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc;
    depthStencilDesc.DepthEnable = TRUE;
    depthStencilDesc.StencilEnable = FALSE;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    DXCShaderCompiler compiler;
    DXGI_FORMAT default_format8_UNORM = DXGI_FORMAT_R8G8B8A8_UNORM;
    DXGI_FORMAT default_format16_FLOAT = DXGI_FORMAT_R16G16B16A16_FLOAT;
    DXGI_FORMAT format32_FLOAT = DXGI_FORMAT_R32G32B32A32_FLOAT;
    {
        auto vsBlob = compiler.CompileShader(L"Shaders/GbufferVS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/PixelShader12.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            { "BONEWEIGHTS",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "BONEINDICES",   0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc);

        // Create Gbuffer pipelineState
        DXGI_FORMAT formats[GBUFFER_TEXTURES_NUM];
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ALBEDO] = FORMAT_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::NORMAL] = FORMAT_NORMAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ROUGH_METAL] = FORMAT_ROUGH_METAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::WORLDPOS_DEPTH] = FORMAT_WORLDPOS_DEPTH;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::VELOCITY_VECTOR] = FORMAT_VELOCITY_VECTOR;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::DIFFUSE_ALBEDO] = FORMAT_DIFFUSE_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::SPECULAR_ALBEDO] = FORMAT_SPECULAR_ALBEDO;

        psBlob = compiler.CompileShader(L"Shaders/GBufferPS.hlsl", L"Main", L"ps_6_8");
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_Gbuffer, inputLayout, layoutSize, GBUFFER_TEXTURES_NUM, formats, depthStencilDesc);

        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_debug, inputLayout, layoutSize, GBUFFER_TEXTURES_NUM, formats, depthStencilDesc, D3D12_CULL_MODE_NONE, D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE);
    }
    {
        auto vsBlob = compiler.CompileShader(L"Shaders/GbufferVS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/PixelShader12.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            { "BONEWEIGHTS",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "BONEINDICES",   0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc);

        // Create Gbuffer pipelineState
        DXGI_FORMAT formats[GBUFFER_TEXTURES_NUM];
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ALBEDO] = FORMAT_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::NORMAL] = FORMAT_NORMAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ROUGH_METAL] = FORMAT_ROUGH_METAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::WORLDPOS_DEPTH] = FORMAT_WORLDPOS_DEPTH;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::VELOCITY_VECTOR] = FORMAT_VELOCITY_VECTOR;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::DIFFUSE_ALBEDO] = FORMAT_DIFFUSE_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::SPECULAR_ALBEDO] = FORMAT_SPECULAR_ALBEDO;

        psBlob = compiler.CompileShader(L"Shaders/GBufferPS.hlsl", L"Main", L"ps_6_8");
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_Gbuffer, inputLayout, layoutSize, GBUFFER_TEXTURES_NUM, formats, depthStencilDesc, D3D12_CULL_MODE_BACK);
    }
    {
        auto vsBlob = compiler.CompileShader(L"Shaders/GbufferInstancedVS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/GBufferPS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            {"BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0  },
            { "BONEWEIGHTS",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "BONEINDICES",   0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);

        // Create Gbuffer pipelineState
        DXGI_FORMAT formats[GBUFFER_TEXTURES_NUM];
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ALBEDO] = FORMAT_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::NORMAL] = FORMAT_NORMAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::ROUGH_METAL] = FORMAT_ROUGH_METAL;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::WORLDPOS_DEPTH] = FORMAT_WORLDPOS_DEPTH;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::VELOCITY_VECTOR] = FORMAT_VELOCITY_VECTOR;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::DIFFUSE_ALBEDO] = FORMAT_DIFFUSE_ALBEDO;
        formats[GBUFFER_RENDER_TARGETS_FORMAT_MAPPINGS::SPECULAR_ALBEDO] = FORMAT_SPECULAR_ALBEDO;

        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_instanced_Gbuffer, inputLayout, layoutSize, GBUFFER_TEXTURES_NUM, formats, depthStencilDesc, D3D12_CULL_MODE_BACK);
    }
    {
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/PixelShader_lightPass.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
		depthStencilDesc.DepthEnable = FALSE;
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_2D, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc);
    }

    {
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/ToneMap_PS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        depthStencilDesc.DepthEnable = FALSE;
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_toneMap, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc);
    }

    {
        auto vsBlob = compiler.CompileShader(L"Shaders/Cubemap_VS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/Cubemap_PS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        depthStencilDesc.DepthEnable = TRUE;
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_Cubemap, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        auto vsBlob = compiler.CompileShader(L"Shaders/Cubemap_VS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/IrradianceConvolutionPS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_IrradianceConv, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        auto vsBlob = compiler.CompileShader(L"Shaders/Cubemap_VS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/PrefilterPS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_Prefilter, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        depthStencilDesc.DepthEnable = TRUE;
        depthStencilDesc.StencilEnable = FALSE;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
        auto vsBlob = compiler.CompileShader(L"Shaders/CubemapDebug_VS.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/CubemapDebug_PS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };

		depthStencilDesc.DepthEnable = FALSE;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_CubemapDebug, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        depthStencilDesc.DepthEnable = TRUE;
        depthStencilDesc.StencilEnable = FALSE;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/BRDF_PS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };

        depthStencilDesc.DepthEnable = TRUE;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_Brdf, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        depthStencilDesc.DepthEnable = FALSE;
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/FXAA_Shader.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_FXAA, inputLayout, layoutSize, 1, &default_format8_UNORM, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        DXGI_FORMAT formats[2];
        formats[0] = FORMAT_ALBEDO;
        formats[1] = FORMAT_ALBEDO;

        depthStencilDesc.DepthEnable = FALSE;
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/TAA_Shader.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_TAA, inputLayout, layoutSize, 2, formats, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    {
        depthStencilDesc.DepthEnable = TRUE;
        auto vsBlob = compiler.CompileShader(L"Shaders/VertexShader_2D.hlsl", L"Main", L"vs_6_8");
        auto psBlob = compiler.CompileShader(L"Shaders/RaytracingPS.hlsl", L"Main", L"ps_6_8");

        D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
        };
        UINT layoutSize = _countof(inputLayout);
        CreatePSO(vsBlob.Get(), psBlob.Get(), pipelineState_raytracingRenderTarget, inputLayout, layoutSize, 1, &default_format16_FLOAT, depthStencilDesc, D3D12_CULL_MODE_NONE);
    }

    // Ray tracing shadows shader
    {
        auto rayTraceBlob = compiler.CompileShader(L"Shaders/RayTracedShadowsShader.hlsl", std::wstring{}, L"lib_6_8");
        CreateRTPSO(rayTraceBlob.Get(), m_rayTracedShadows.rtpso);
    }
    // Ray tracing reflections shader
    {
        auto rayTraceBlob = compiler.CompileShader(L"Shaders/RayTracedReflectionsShader.hlsl", std::wstring{}, L"lib_6_8");
        CreateRTPSO(rayTraceBlob.Get(), m_rayTracedReflections.rtpso);
    }
    // Ray tracing AO shader
    {
        auto rayTraceBlob = compiler.CompileShader(L"Shaders/RayTracedAOShader.hlsl", std::wstring{}, L"lib_6_8");
        CreateRTPSO(rayTraceBlob.Get(), m_rayTracedAO.rtpso);
    }

    // Compute shader
    {
        auto computeBlob = compiler.CompileShader(L"Shaders/ComputeShader.hlsl", L"Main", L"cs_6_8");
        CreateComputePSO(computeBlob.Get(), pipelineState_compute);
    }
}

void DX12::CreatePSO(IDxcBlob* vsBlob, IDxcBlob* psBlob, Microsoft::WRL::ComPtr<ID3D12PipelineState>& PSO_pipeline, const D3D12_INPUT_ELEMENT_DESC* inputLayout, const UINT size, const UINT num_renderTargets,
    const DXGI_FORMAT* formats, D3D12_DEPTH_STENCIL_DESC& depthStencilDesc, D3D12_CULL_MODE cull_mode, D3D12_PRIMITIVE_TOPOLOGY_TYPE topology)
{
    HRESULT hr;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = { inputLayout, size };
    psoDesc.pRootSignature = m_rasterRootSignature.Get();
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState.CullMode = cull_mode;
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState.DepthEnable = depthStencilDesc.DepthEnable;
	psoDesc.DepthStencilState.DepthWriteMask = depthStencilDesc.DepthWriteMask;
	psoDesc.DepthStencilState.DepthFunc = depthStencilDesc.DepthFunc;
    psoDesc.DSVFormat = depthStencilDesc.DepthEnable ? DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_UNKNOWN;
    psoDesc.DepthStencilState.StencilEnable = depthStencilDesc.StencilEnable;
    //psoDesc.DepthStencilState.DepthWriteMask = useDepth ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    //psoDesc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
    //psoDesc.DSVFormat = useDepth ? DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_UNKNOWN;

    psoDesc.SampleMask = UINT_MAX;
    psoDesc.PrimitiveTopologyType = topology;
    psoDesc.NumRenderTargets = num_renderTargets;
    for (UINT i = 0; i < psoDesc.NumRenderTargets; ++i)
        psoDesc.RTVFormats[i] = formats[i];
    psoDesc.SampleDesc.Count = 1;

    hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&PSO_pipeline));
    COM_ERROR_IF_FAILED(hr, "Failed to create pipeline state");
}

void DX12::CreateComputePSO(IDxcBlob* computeBlob, Microsoft::WRL::ComPtr<ID3D12PipelineState>& PSO_pipeline)
{
    HRESULT hr;

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = m_computeRootSignature.Get();
    psoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
    psoDesc.NodeMask = 0;
    psoDesc.CachedPSO.CachedBlobSizeInBytes = 0;
    psoDesc.CachedPSO.pCachedBlob = nullptr;
    psoDesc.CS.BytecodeLength = computeBlob->GetBufferSize();
    psoDesc.CS.pShaderBytecode = computeBlob->GetBufferPointer();

    hr = device->CreateComputePipelineState(&psoDesc, IID_PPV_ARGS(&PSO_pipeline));
}

void DX12::CreateLocalRootSignatureSubobjects(CD3DX12_STATE_OBJECT_DESC* raytracingPipeline)
{
    // Local root signature to be used in a ray gen shader
    {
        auto* localRootSubobject = raytracingPipeline->CreateSubobject<CD3DX12_LOCAL_ROOT_SIGNATURE_SUBOBJECT>();
        assert(m_localRaytracingRootSignature != nullptr && "Local root signature is null!");
        localRootSubobject->SetRootSignature(m_localRaytracingRootSignature.Get());
        // Shader association
        auto* rootSignatureAssociation = raytracingPipeline->CreateSubobject<CD3DX12_SUBOBJECT_TO_EXPORTS_ASSOCIATION_SUBOBJECT>();
        rootSignatureAssociation->SetSubobjectToAssociate(*localRootSubobject);
        rootSignatureAssociation->AddExport(c_raygenShaderName);
    }
}

void DX12::CreateRTPSO(IDxcBlob* rayTracingBlob, Microsoft::WRL::ComPtr<ID3D12StateObject>& rtpso)
{

    D3D12_DXIL_LIBRARY_DESC dxilLibDesc = {};
    dxilLibDesc.DXILLibrary.BytecodeLength = rayTracingBlob->GetBufferSize();
    dxilLibDesc.DXILLibrary.pShaderBytecode = rayTracingBlob->GetBufferPointer();
    CD3DX12_STATE_OBJECT_DESC raytracingPipeline{ D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE };

    auto lib = raytracingPipeline.CreateSubobject<CD3DX12_DXIL_LIBRARY_SUBOBJECT>();
    D3D12_SHADER_BYTECODE libdxil = CD3DX12_SHADER_BYTECODE(dxilLibDesc.DXILLibrary.pShaderBytecode, dxilLibDesc.DXILLibrary.BytecodeLength);
    lib->SetDXILLibrary(&libdxil);
    lib->DefineExport(c_raygenShaderName);
    lib->DefineExport(c_closestHitShaderName);
    lib->DefineExport(c_missShaderName);

    auto hitGroup = raytracingPipeline.CreateSubobject<CD3DX12_HIT_GROUP_SUBOBJECT>();
    hitGroup->SetClosestHitShaderImport(c_closestHitShaderName);
    hitGroup->SetHitGroupExport(c_hitGroupName);
    hitGroup->SetHitGroupType(D3D12_HIT_GROUP_TYPE_TRIANGLES);

    auto shaderConfig = raytracingPipeline.CreateSubobject<CD3DX12_RAYTRACING_SHADER_CONFIG_SUBOBJECT>();
    UINT payloadSize = 5 * sizeof(float);   // float4 color + float hitT
    UINT attributeSize = 2 * sizeof(float); // float2 barycentrics
    shaderConfig->Config(payloadSize, attributeSize);

    //CreateLocalRootSignatureSubobjects(&raytracingPipeline);

    auto globalRootSignature = raytracingPipeline.CreateSubobject<CD3DX12_GLOBAL_ROOT_SIGNATURE_SUBOBJECT>();
    globalRootSignature->SetRootSignature(m_globalRaytracingRootSignature.Get());

    auto pipelineConfig = raytracingPipeline.CreateSubobject<CD3DX12_RAYTRACING_PIPELINE_CONFIG_SUBOBJECT>();
    UINT maxRecursionDepth = 1; // primary rays only
    pipelineConfig->Config(maxRecursionDepth);

#if _DEBUG
    PrintStateObjectDesc(raytracingPipeline);
#endif

    HRESULT hr = device->CreateStateObject(raytracingPipeline, IID_PPV_ARGS(&rtpso));
    COM_ERROR_IF_FAILED(hr, "Failed to create raytracing state object!");
}

void DX12::CreateSBT(D3D12_DISPATCH_RAYS_DESC& dispatchDesc, UINT numHitGroups, ECS::rayTracingResources& rtResources, UINT32 screenWidth, UINT32 screenHeight)
{
    rtResources.m_sbtUploadBuffer.Reset();

    constexpr UINT shaderIdSize = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
    constexpr UINT shaderTableAlignment = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT;

    const UINT recordSize = shaderTableAlignment;
    const UINT sbtSize = recordSize * (1 + 1 + numHitGroups);

    CD3DX12_HEAP_PROPERTIES uploadHeapProps(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC sbtBufferDesc = CD3DX12_RESOURCE_DESC::Buffer(sbtSize);

    HRESULT hr = device->CreateCommittedResource(
        &uploadHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &sbtBufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&rtResources.m_sbtUploadBuffer)
    );

    COM_ERROR_IF_FAILED(hr, "failed to create SBT upload heap committed resource!");

    uint8_t* pData = nullptr;
    rtResources.m_sbtUploadBuffer->Map(
        0,
        nullptr,
        reinterpret_cast<void**>(&pData)
    );

    Microsoft::WRL::ComPtr<ID3D12StateObjectProperties> stateObjectProps;
    rtResources.rtpso.As(&stateObjectProps);

    void* raygenID = stateObjectProps->GetShaderIdentifier(c_raygenShaderName);
    void* missID = stateObjectProps->GetShaderIdentifier(c_missShaderName);
    void* hitID = stateObjectProps->GetShaderIdentifier(c_hitGroupName);

    if (!raygenID)
        std::cerr << "RayGen shader ID is null!\n";

    if (!missID)
        std::cerr << "Miss shader ID is null!\n";

    if (!hitID)
        std::cerr << "Hit group shader ID is null!\n";

    memcpy(pData, raygenID, shaderIdSize);
    memcpy(pData + recordSize, missID, shaderIdSize);

    for (UINT i = 0; i < numHitGroups; ++i)
    {
        memcpy(pData + recordSize * (2 + i), hitID, shaderIdSize);
    }

    rtResources.m_sbtUploadBuffer->Unmap(0, nullptr);

    const D3D12_GPU_VIRTUAL_ADDRESS sbtAddress = rtResources.m_sbtUploadBuffer->GetGPUVirtualAddress();

    dispatchDesc = D3D12_DISPATCH_RAYS_DESC();
    dispatchDesc.Width = screenWidth;
    dispatchDesc.Height = screenHeight;
    dispatchDesc.Depth = 1;

    dispatchDesc.RayGenerationShaderRecord.StartAddress = sbtAddress;
    dispatchDesc.RayGenerationShaderRecord.SizeInBytes = recordSize;

    dispatchDesc.MissShaderTable.StartAddress = sbtAddress + recordSize;
    dispatchDesc.MissShaderTable.StrideInBytes = recordSize;
    dispatchDesc.MissShaderTable.SizeInBytes = recordSize;

    dispatchDesc.HitGroupTable.StartAddress = sbtAddress + 2 * recordSize;
    dispatchDesc.HitGroupTable.StrideInBytes = recordSize;
    dispatchDesc.HitGroupTable.SizeInBytes = numHitGroups * recordSize;
}

void DX12::CreateDepthStencilBuffer(const int width, const int height)
{
    HRESULT hr;
    DXGI_FORMAT depthFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

    CD3DX12_RESOURCE_DESC depthDesc = CD3DX12_RESOURCE_DESC::Tex2D(
        depthFormat,
        width,
        height,
        1, 1, // array size, mip levels
        1, 0, // sample count, quality
        D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL
    );

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = depthFormat;
    clearValue.DepthStencil.Depth = 1.0f;
    clearValue.DepthStencil.Stencil = 0;

    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
    hr = device->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &depthDesc,
        D3D12_RESOURCE_STATE_DEPTH_WRITE,
        &clearValue,
        IID_PPV_ARGS(&depthStencilBuffer)
    );
    COM_ERROR_IF_FAILED(hr, "Failed to commit resource");

    device->CreateDepthStencilView(
        depthStencilBuffer.Get(),
        nullptr,
        dsvHeap->GetCPUDescriptorHandleForHeapStart()
    );
}

void DX12::CreateIndirectPipeline()
{
	UINT INDIRECT_COMMAND_PARAMETER_INDEX = 28;
    D3D12_INDIRECT_ARGUMENT_DESC args[2] = {};
    args[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT;
	args[0].Constant.RootParameterIndex = INDIRECT_COMMAND_PARAMETER_INDEX; // IndirectDrawArgs root parameter index
    args[0].Constant.DestOffsetIn32BitValues = 0;
    args[0].Constant.Num32BitValuesToSet = 1;

    args[1].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

    D3D12_COMMAND_SIGNATURE_DESC desc = {};
    desc.ByteStride = sizeof(ECS::IndirectCommand);
    desc.NumArgumentDescs = 2;
    desc.pArgumentDescs = args;
    desc.NodeMask = 0;

    HRESULT hr = GetDevice()->CreateCommandSignature(
        &desc,
        GetRasterRootSignature(),
        IID_PPV_ARGS(&m_commandSignature)
    );
    COM_ERROR_IF_FAILED(hr, "Failed to create Indirect Command Signature!");
}

void DX12::InitializeBuffers()
{
    dynamicCB = std::make_unique<DynamicUploadBuffer>(device.Get(), 8 * 1024 * 1024); // 8 MB

    CD3DX12_DESCRIPTOR_RANGE1 srvRangeGbuffer;
    srvRangeGbuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, GBUFFER_TEXTURES_NUM, 0, 0); // space0

    CD3DX12_DESCRIPTOR_RANGE1 cubeMapRange;
    cubeMapRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 8, 0); // t8 space0 cubeMap

    CD3DX12_DESCRIPTOR_RANGE1 srvRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 3, 0, 1); // space1

    CD3DX12_DESCRIPTOR_RANGE1 hdrTextRange;
    hdrTextRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 3); // space3

    CD3DX12_DESCRIPTOR_RANGE1 srvLightsStructuredBuffer;
    srvLightsStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 2); // space2 lights' data SRV

    CD3DX12_DESCRIPTOR_RANGE1 srvShadowsStructuredBuffer;
    srvShadowsStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 2); // t1 space2 shadows' data SRV

    CD3DX12_DESCRIPTOR_RANGE1 prefilterRange;
    prefilterRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 4); // t0 space4 prefilterMap

    CD3DX12_DESCRIPTOR_RANGE1 irradianceRange;
    irradianceRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 4); // t1 space4 irradianceMap

    CD3DX12_DESCRIPTOR_RANGE1 brdfRange;
    brdfRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 2, 4); // t2 space4 brdfMap

    CD3DX12_DESCRIPTOR_RANGE1 raytracingUAVRange;
    raytracingUAVRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 5); // u0 space5 raytracing UAV output

    CD3DX12_DESCRIPTOR_RANGE1 raytracingSrvRange;
    raytracingSrvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 6); // space6 raytracing srv

    CD3DX12_DESCRIPTOR_RANGE1 raytracedShadowsLightPassSrvRange;
    raytracedShadowsLightPassSrvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 3, 4); // t3 space4 raytraced shadows lightpass input

    CD3DX12_DESCRIPTOR_RANGE1 computeLightPassSrvRange;
    computeLightPassSrvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 4, 4); // t5 space4 compute lightpass input

    CD3DX12_DESCRIPTOR_RANGE1 srvSkinningStructuredBuffer;
    srvSkinningStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 8); // u1 space8 test compute output

    CD3DX12_DESCRIPTOR_RANGE1 raytracedReflectionsLightPassSrvRange;
    raytracedReflectionsLightPassSrvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 4, 4); // t4 space4 raytraced reflections lightpass input

    CD3DX12_DESCRIPTOR_RANGE1 raytracedAOLightPassSrvRange;
    raytracedAOLightPassSrvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 5, 4); // t5 space4 raytraced ambient occlusion lightpass input

    CD3DX12_DESCRIPTOR_RANGE1 lightPassRange;
    lightPassRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 7, 0); // t7 space0 lightPassMap
    
    CD3DX12_DESCRIPTOR_RANGE1 bindlessTextures;
    bindlessTextures.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, UINT_MAX, 0, 10); // t0 space10 bindless textures

    CD3DX12_DESCRIPTOR_RANGE1 srvMeshDataOffsetsStructuredBuffer;
    srvMeshDataOffsetsStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 3, 11); // t3 space10 mesh data offsets SRV

    CD3DX12_DESCRIPTOR_RANGE1 srvInstanceDataStructuredBuffer;
    srvInstanceDataStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 9); // t0 space9 instance data SRV

    CD3DX12_DESCRIPTOR_RANGE1 taaHistoryRange;
    taaHistoryRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 12); // t0 space12 TAA history buffer

    CD3DX12_ROOT_PARAMETER1 rootParams[static_cast<UINT>(RootSlot::Raster::Count)];
    // Slot 0 - 4
    rootParams[static_cast<UINT>(RootSlot::Raster::CameraVS)].InitAsConstantBufferView(0, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_VERTEX); // b0 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::LightPS)].InitAsConstantBufferView(0, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL);   // b0 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::MaterialTexPS)].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);                            // t1 space1
    rootParams[static_cast<UINT>(RootSlot::Raster::SkinningInputVS)].InitAsConstantBufferView(1, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_VERTEX); // b1 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::GbufferTexPS)].InitAsDescriptorTable(1, &srvRangeGbuffer, D3D12_SHADER_VISIBILITY_ALL);                        // t0 space0

    rootParams[static_cast<UINT>(RootSlot::Raster::MaterialBuffer)].InitAsConstantBufferView(1, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL); // b1 space0

    // Slot 6 - 14
    rootParams[static_cast<UINT>(RootSlot::Raster::CameraPS)].InitAsConstantBufferView(2, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL);  // b2 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::LightsStructuredBuffer)].InitAsDescriptorTable(1, &srvLightsStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL); // t0 space2
    rootParams[static_cast<UINT>(RootSlot::Raster::CubemapPS)].InitAsDescriptorTable(1, &hdrTextRange, D3D12_SHADER_VISIBILITY_PIXEL);                          // t0 space3
    rootParams[static_cast<UINT>(RootSlot::Raster::GbufferCubePS)].InitAsDescriptorTable(1, &cubeMapRange, D3D12_SHADER_VISIBILITY_PIXEL);                      // t8 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::PbrParamsPS)].InitAsConstantBufferView(3, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL);   // b3 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::PrefilterMap)].InitAsDescriptorTable(1, &prefilterRange, D3D12_SHADER_VISIBILITY_PIXEL);                     // t0 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::IrradianceMap)].InitAsDescriptorTable(1, &irradianceRange, D3D12_SHADER_VISIBILITY_PIXEL);                   // t1 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::BrdfLUT)].InitAsDescriptorTable(1, &brdfRange, D3D12_SHADER_VISIBILITY_PIXEL);                               // t2 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::GlobalLightData)].InitAsConstantBufferView(4, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL); // b4 space0

    // Slot 15 - 29
    rootParams[static_cast<UINT>(RootSlot::Raster::TlasSRV)].InitAsShaderResourceView(0, 5, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);        // t0 space5
    rootParams[static_cast<UINT>(RootSlot::Raster::RtUAVOutput)].InitAsDescriptorTable(1, &raytracingUAVRange, D3D12_SHADER_VISIBILITY_ALL);                    // u0 space5
    rootParams[static_cast<UINT>(RootSlot::Raster::RtShadowsSRV)].InitAsDescriptorTable(1, &raytracingSrvRange, D3D12_SHADER_VISIBILITY_PIXEL);                  // t0 space6
    rootParams[static_cast<UINT>(RootSlot::Raster::RtShadowsInput)].InitAsDescriptorTable(1, &raytracedShadowsLightPassSrvRange, D3D12_SHADER_VISIBILITY_PIXEL); // t3 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::SkinningOutput)].InitAsDescriptorTable(1, &srvSkinningStructuredBuffer, D3D12_SHADER_VISIBILITY_VERTEX);      // u1 space8
    rootParams[static_cast<UINT>(RootSlot::Raster::ShadowsData)].InitAsDescriptorTable(1, &srvShadowsStructuredBuffer, D3D12_SHADER_VISIBILITY_PIXEL);          // t1 space2
    rootParams[static_cast<UINT>(RootSlot::Raster::RtReflections)].InitAsDescriptorTable(1, &raytracedReflectionsLightPassSrvRange, D3D12_SHADER_VISIBILITY_PIXEL); // t4 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::RtAmbientOccl)].InitAsDescriptorTable(1, &raytracedAOLightPassSrvRange, D3D12_SHADER_VISIBILITY_PIXEL);      // t5 space4
    rootParams[static_cast<UINT>(RootSlot::Raster::PostProcessParamsPS)].InitAsConstantBufferView(5, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_PIXEL);   // b5 space0
    rootParams[static_cast<UINT>(RootSlot::Raster::LightPassTexPS)].InitAsDescriptorTable(1, &lightPassRange, D3D12_SHADER_VISIBILITY_PIXEL);                    // t7 space0
	rootParams[static_cast<UINT>(RootSlot::Raster::InstanceDataBuffer)].InitAsDescriptorTable(1, &srvInstanceDataStructuredBuffer, D3D12_SHADER_VISIBILITY_VERTEX); // t0 space9
    rootParams[static_cast<UINT>(RootSlot::Raster::BindlessTextures)].InitAsDescriptorTable(1, &bindlessTextures, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParams[static_cast<UINT>(RootSlot::Raster::MeshDataOffsets)].InitAsDescriptorTable(1, &srvMeshDataOffsetsStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL);
    rootParams[static_cast<UINT>(RootSlot::Raster::IndirectDrawArgs)].InitAsConstants(1, 6, 0, D3D12_SHADER_VISIBILITY_ALL);
    rootParams[static_cast<UINT>(RootSlot::Raster::TaaHistoryTexPS)].InitAsDescriptorTable(1, &taaHistoryRange, D3D12_SHADER_VISIBILITY_PIXEL);                    // t0 space12

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSigDesc;
    rootSigDesc.Init_1_1(_countof(rootParams), rootParams, 1, &samplerDesc, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    CreateRootSignature(rootSigDesc, m_rasterRootSignature);


    // Ray tracing root signatures
    CD3DX12_DESCRIPTOR_RANGE1 bindlessTexturesRT;
    bindlessTexturesRT.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, UINT_MAX, 0, 10); // t0 space10 bindless textures
    CD3DX12_DESCRIPTOR_RANGE1 srvRtVertexStructuredBuffer;
    srvRtVertexStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 11); // t1 space10 vertex data SRV for rt reflections
    CD3DX12_DESCRIPTOR_RANGE1 srvRtIndexStructuredBuffer;
    srvRtIndexStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 2, 11); // t2 space10 index data SRV for rt reflections
    CD3DX12_DESCRIPTOR_RANGE1 srvRtMeshDataOffsetsStructuredBuffer;
    srvRtMeshDataOffsetsStructuredBuffer.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 3, 11); // t3 space10 mesh data offsets SRV for rt reflections
    CD3DX12_DESCRIPTOR_RANGE1 hitDistanceUAVRange;
    hitDistanceUAVRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 1, 5); // u1 space5 hit distance UAV for rt reflections

    CD3DX12_ROOT_PARAMETER1 globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::Count)];

    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::GbufferTex)].InitAsDescriptorTable(1, &srvRangeGbuffer, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::TlasSRV)].InitAsShaderResourceView(0, 6, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtUAVOutput)].InitAsDescriptorTable(1, &raytracingUAVRange, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::LightsStructuredBuffer)].InitAsDescriptorTable(1, &srvLightsStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::GlobalLightData)].InitAsConstantBufferView(4, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::CameraData)].InitAsConstantBufferView(0, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::BindlessTextures)].InitAsDescriptorTable(1, &bindlessTexturesRT, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtVertexData)].InitAsDescriptorTable(1, &srvRtVertexStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtIndexData)].InitAsDescriptorTable(1, &srvRtIndexStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtMeshDataOffsets)].InitAsDescriptorTable(1, &srvRtMeshDataOffsetsStructuredBuffer, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtReflectionParams)].InitAsConstantBufferView(6, 1, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtAoParams)].InitAsConstantBufferView(5, 1, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::HitDistanceUAV)].InitAsDescriptorTable(1, &hitDistanceUAVRange, D3D12_SHADER_VISIBILITY_ALL);
    globalRaytracingRootParams[static_cast<UINT>(RootSlot::RayTracing::RtShadowsParams)].InitAsConstantBufferView(7, 1, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC globalRaytracingRootSigDesc;
    globalRaytracingRootSigDesc.Init_1_1(_countof(globalRaytracingRootParams), globalRaytracingRootParams, 1, &samplerDesc, D3D12_ROOT_SIGNATURE_FLAG_NONE);
    CreateRootSignature(globalRaytracingRootSigDesc, m_globalRaytracingRootSignature);


    CD3DX12_DESCRIPTOR_RANGE1 srvSkinningStructuredBufferIn;
    srvSkinningStructuredBufferIn.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 8); // t0 space8
    CD3DX12_DESCRIPTOR_RANGE1 srvSkinningStructuredBufferOut;
    srvSkinningStructuredBufferOut.Init(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 1, 8); // u1 space8

    CD3DX12_ROOT_PARAMETER1 computeRootParams[static_cast<UINT>(RootSlot::Compute::Count)];

    computeRootParams[static_cast<UINT>(RootSlot::Compute::SkinningInput)].InitAsDescriptorTable(1, &srvSkinningStructuredBufferIn, D3D12_SHADER_VISIBILITY_ALL);
    computeRootParams[static_cast<UINT>(RootSlot::Compute::SkinningParams)].InitAsConstantBufferView(0, 8, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_ALL);
    computeRootParams[static_cast<UINT>(RootSlot::Compute::SkinningOutput)].InitAsDescriptorTable(1, &srvSkinningStructuredBufferOut, D3D12_SHADER_VISIBILITY_ALL);

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC computeRootSigDesc;
    computeRootSigDesc.Init_1_1(_countof(computeRootParams), computeRootParams, 1, &samplerDesc, D3D12_ROOT_SIGNATURE_FLAG_NONE);
    CreateRootSignature(computeRootSigDesc, m_computeRootSignature);
}

// Transition back buffer to render target
void DX12::TransitionBackBufferToRTV()
{
    m_barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        renderTargets[frameIndex].Get(),
        D3D12_RESOURCE_STATE_PRESENT,
        D3D12_RESOURCE_STATE_RENDER_TARGET
    );
    commandList->ResourceBarrier(1, &m_barrier);
}

// Transition back buffer to present
void DX12::TransitionBackBufferToPresent()
{
    m_barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        renderTargets[frameIndex].Get(),
        D3D12_RESOURCE_STATE_RENDER_TARGET,
        D3D12_RESOURCE_STATE_PRESENT
    );
    commandList->ResourceBarrier(1, &m_barrier);
}

void DX12::SetRenderTargetToBackBuffer()
{
    // Set render target
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart(), frameIndex, rtvDescriptorSize);
    // Set depth-stencil
    dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
    commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);
    // Clear render target to a color
    const float clearColor[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(
        dsvHandle,
        D3D12_CLEAR_FLAG_DEPTH,
        1.0f,
        0,
        0,
        nullptr
    );
}
void DX12::StartRenderFrame(GFXGui& gui, Camera& camera, int width, int height, float& dt)
{
    // Reset allocator and command list
    ResetCommands();
    dynamicCB->Reset();

    TransitionBackBufferToRTV();
    ID3D12DescriptorHeap* heaps[] = { sharedSrvHeap.Get() };
    commandList->SetDescriptorHeaps(1, heaps);

    if (GetRasterRootSignature())
        commandList->SetGraphicsRootSignature(GetRasterRootSignature());
    commandList->SetPipelineState(pipelineState.Get());

    D3D12_VIEWPORT viewport = { 0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f };
    D3D12_RECT scissorRect = { 0, 0, width, height };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissorRect);


    SetRenderTargetToBackBuffer();
}

void DX12::EndRenderFrame(GFXGui& gui, Camera& camera, int width, int height, float& dt)
{

    gui.EndRender(commandList.Get());

    TransitionBackBufferToPresent();
    SubmitCommand();
    UINT syncInterval = m_vsync ? 1 : 0;
    UINT presentFlags = 0;

    if (!m_vsync)
    {
        presentFlags = DXGI_PRESENT_ALLOW_TEARING;
    }

    HRESULT hr = swapChain->Present(syncInterval, presentFlags);
    if (FAILED(hr))
    {
        COM_ERROR_IF_FAILED(hr, "Failed to present swap chain");
    }
    //Update frame index
    frameIndex = swapChain->GetCurrentBackBufferIndex();
}
