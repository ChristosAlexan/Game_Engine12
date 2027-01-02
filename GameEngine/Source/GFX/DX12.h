#pragma once

#include "DX12Includes.h"
#include "DescriptorAllocator.h"
#include "Camera.h"
#include "RectShape12.h"
#include "CubeShape12.h"
#include "DXCShaderCompiler.h"
#include "ConstantBufferTypes.h"
#include "DynamicUploadBuffer.h"
#include "AppTimer.h"
#include "GFXGui.h"
#include "RenderTargetTexture.h"
#include "RayTraceData.h"


#include <Streamline/sl.h>
#include <Streamline/sl_dlss.h>
#include <Streamline/sl_dlss_d.h>

enum AA_METHOD
{
	AA_TAA = 0,
	AA_FXAA = 1,
	AA_DLSS = 2
};

enum DLSS_UPSCALE_MODE
{
	DLAA = 0,
	DLSS_QUALITY = 1,
	DLSS_BALANCED = 2,
	DLSS_PERFORMANCE = 3,
	DLSS_ULTRA_PERFORMANCE = 4
};

class DX12
{
public:
	DX12();
	~DX12();
	

	uint32_t GetScreenWidth();
	uint32_t GetScreenHeight();
	uint32_t GetRenderWidth();
	uint32_t GetRenderHeight();

	Microsoft::WRL::ComPtr<ID3D12Resource> CreateRaytracingInstanceUploadBuffer(UINT64 size, const void* initData);
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateRayTracingBuffer(UINT64 size, D3D12_RESOURCE_STATES initialState);
	void WaitForGPU(ID3D12CommandQueue* commandQueue, ID3D12Fence* fence, HANDLE fenceEvent, UINT64& fenceValue);



	bool InitStreamline();
	void Initialize(HWND hwnd, const int width, const int height);
	void CreateDeviceAndFactory();
	void CreateCommandObjects();
	void CreateSwapChainAndRTVs(HWND& hwnd, const int width, const int height);
	void CreateFenceAndSyncObjects();
	void CreateSamplerStates();
	void CreateRootSignature(CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC& rootSigDesc, Microsoft::WRL::ComPtr<ID3D12RootSignature>& rootSignature);
	void CreateDescriptorHeaps();
	void InitializeShaders();
	void CreatePSO(IDxcBlob* vsBlob, IDxcBlob* psBlob, Microsoft::WRL::ComPtr<ID3D12PipelineState>& PSO_pipeline, const D3D12_INPUT_ELEMENT_DESC* inputLayout, const UINT size, 
		const UINT num_renderTargets, const DXGI_FORMAT* formats, D3D12_DEPTH_STENCIL_DESC& depthStencilDesc, D3D12_CULL_MODE cull_mode = D3D12_CULL_MODE_BACK, D3D12_PRIMITIVE_TOPOLOGY_TYPE topology = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
	void CreateComputePSO(IDxcBlob* computeBlob, Microsoft::WRL::ComPtr<ID3D12PipelineState>& PSO_pipeline);
	void CreateLocalRootSignatureSubobjects(CD3DX12_STATE_OBJECT_DESC* raytracingPipeline);
	void CreateRTPSO(IDxcBlob* rayTracingBlob, Microsoft::WRL::ComPtr<ID3D12StateObject>& rtpso, UINT maxRecursionDepth = 1);
	void CreateSBT(D3D12_DISPATCH_RAYS_DESC& dispatchDesc, UINT numHitGroups, ECS::rayTracingResources& rtResources, UINT32 screenWidth, UINT32 screenHeight);
	void CreateDepthStencilBuffer(const int width, const int height);
	void CreateIndirectPipeline();
	void InitializeBuffers();
	void TransitionBackBufferToRTV();
	void TransitionBackBufferToPresent();
	void SetRenderTargetToBackBuffer();
	void StartRenderFrame(GFXGui& gui, Camera& camera, const int width, const int height, float& dt);
	void EndRenderFrame(GFXGui& gui, Camera& camera, const int width, const int height, float& dt);

	void ResetCommands();
	void ResetCommandList();
	void SubmitCommand();
	void InitDescAllocator(ID3D12DescriptorHeap* heap);

	ID3D12CommandQueue* GetCommandQueue() const;
	ID3D12Device5* GetDevice() const;
	ID3D12GraphicsCommandList5* GetCmdList() const;
	ID3D12CommandAllocator* GetCommandAllocator() const;
	ID3D12DescriptorHeap* GetRtvHeap() const;
	ID3D12DescriptorHeap* GetSharedSrvHeap() const;
	DescriptorAllocator* GetDescriptorAllocator() const;
	ID3D12RootSignature* GetRasterRootSignature() const;
	ID3D12RootSignature* GetGlobalRaytracingRootSignature() const;
	ID3D12RootSignature* GetLocalRaytracingRootSignature() const;
	ID3D12RootSignature* GetComputeRootSignature() const;
	ID3D12CommandSignature* GetCommandSignature() const;

	void DispatchRaytracing(D3D12_DISPATCH_RAYS_DESC& dispatchDesc);

	ECS::rayTracingResources& GetRayTracedShadowsResources();
	ECS::rayTracingResources& GetRayTracedReflectionsResources();
	ECS::rayTracingResources& GetRayTracedAOResources();
public:
	DXCShaderCompiler shaderCompiler;
	std::unique_ptr<DynamicUploadBuffer> dynamicCB;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap;
	UINT frameIndex = 0;
	UINT rtvDescriptorSize;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState, pipelineState_2D, pipelineState_toneMap, pipelineState_Gbuffer, pipelineState_instanced_Gbuffer, pipelineState_debug,
		pipelineState_Cubemap, pipelineState_CubemapDebug, pipelineState_IrradianceConv, pipelineState_Prefilter, pipelineState_Brdf, 
		pipelineState_raytracingRenderTarget, pipelineState_compute, pipelineState_FXAA, pipelineState_TAA;

	Microsoft::WRL::ComPtr<ID3D12Fence> fence;
	UINT64 fenceValue = 0;
	HANDLE fenceEvent = nullptr;

	uint32_t m_vsync;

	//Ray tracing descs
	D3D12_DISPATCH_RAYS_DESC rtShadows_dispatchDesc;
	D3D12_DISPATCH_RAYS_DESC rtReflections_dispatchDesc;
	D3D12_DISPATCH_RAYS_DESC rtAO_dispatchDesc;

	Microsoft::WRL::ComPtr<ID3D12Resource> renderTargets[2];
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilBuffer;

	AA_METHOD m_aaMethod = AA_METHOD::AA_DLSS;
	DLSS_UPSCALE_MODE m_dlssUpscaleMode = DLSS_UPSCALE_MODE::DLSS_BALANCED;
	sl::DLSSMode m_dlssMode = sl::DLSSMode::eDLAA;

private:
	uint32_t m_screenWidth, m_screenHeight;
	uint32_t m_renderWidth, m_renderHeight;

	Microsoft::WRL::ComPtr<ID3D12Device5> device;
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList5> commandList;
	Microsoft::WRL::ComPtr<IDXGISwapChain3> swapChain;


	std::unique_ptr<DescriptorAllocator> m_descAllocator;
	
	Microsoft::WRL::ComPtr<IDXGIFactory7> factory;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rasterRootSignature, m_globalRaytracingRootSignature, m_localRaytracingRootSignature, m_computeRootSignature;


	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> sharedSrvHeap;
	Microsoft::WRL::ComPtr<ID3D12CommandSignature> m_commandSignature;
	CD3DX12_RESOURCE_BARRIER m_barrier;

	// SAMPLE DESCS
	CD3DX12_STATIC_SAMPLER_DESC samplerDesc;

	AppTimer timer;

	ECS::rayTracingResources m_rayTracedShadows, m_rayTracedReflections, m_rayTracedAO;
	const wchar_t* c_hitGroupName = L"MyHitGroup";
	const wchar_t* c_raygenShaderName = L"MyRaygenShader";
	const wchar_t* c_closestHitShaderName = L"MyClosestHitShader";
	const wchar_t* c_missShaderName = L"MyMissShader";
};

