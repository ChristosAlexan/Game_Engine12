#pragma once
#include "DX12Includes.h"
#include "VertexBuffer12.h"
#include "IndexBuffer12.h"
#include <vector>
#include "Vertex.h"
#include "MaterialECS.h"
#include "RayTraceData.h"
#include "StructuredBuffer.h"
#include <entt.hpp>

namespace ECS
{
    struct GPUSkinningBufferVertexData
    {
        DirectX::XMFLOAT4 position;
        DirectX::XMFLOAT4 boneWeights;
        uint32_t boneIndices[4] = { 0,0,0,0 };
        DirectX::XMFLOAT4 normal;
        DirectX::XMFLOAT4 tangent;
        DirectX::XMFLOAT4 binormal;
    };

    struct GPUSkinningBufferVertexDataOutput
    {
        DirectX::XMFLOAT3 position;
        float padding = 0.0f;
        DirectX::XMFLOAT3 normal;
        float padding1 = 0.0f;
        DirectX::XMFLOAT3 tangent;
        float padding2 = 0.0f;
        DirectX::XMFLOAT3 binormal;
        uint32_t meshIndex = 0;
        DirectX::XMFLOAT3 prevPosition;
        float padding3 = 0.0f;
    };

    enum MESH_TYPE
    {
        QUAD = 0,
        CUBE = 1,
        STATIC_MESH = 2,
        SKELETAL_MESH = 3,
        LIGHT = 4
    };

    struct MeshData 
    {
        D3D12_CPU_DESCRIPTOR_HANDLE skinningCpuHandleIn{};
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        MESH_TYPE mesh_type;
        StructuredBuffer<GPUSkinningBufferVertexData> skinningVertexBuffer;
    };

    struct InstanceData
    {
        DirectX::XMFLOAT4X4 worldMatrix;
        DirectX::XMFLOAT4 baseColor;
        float metalness;
        float roughness;
        uint32_t hasTextures;
        uint32_t useAlbedo;
        uint32_t useNormals;
        uint32_t useRoughnessMetal;
        uint32_t materialIndex; // For bindless textures
        uint32_t padding[3];
    };


    struct GpuMesh 
    {
        D3D12_GPU_DESCRIPTOR_HANDLE skinningGpuHandleIn{};
     
        VertexBuffer12<Vertex> vertexBuffer;
        IndexBuffer12 indexBuffer;
        uint32_t vertexCount = 0;
        uint32_t indexCount = 0;
		std::shared_ptr<ECS::BLAS> blas;
        std::shared_ptr<MeshData> cpuMesh;

        void Upload(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList) 
        {
            vertexBuffer.Initialize(device, cmdList, cpuMesh->vertices.data(), cpuMesh->vertices.size());
            vertexCount = static_cast<uint32_t>(cpuMesh->vertices.size());

            if(cpuMesh->indices.size() > 0)
            {
                indexBuffer.Initialize(device, cmdList, cpuMesh->indices.data(), (uint32_t)cpuMesh->indices.size());
                indexCount = static_cast<uint32_t>(cpuMesh->indices.size());
            }
       
        }

        void Draw(ID3D12GraphicsCommandList* cmdList)
        {
            cmdList->IASetVertexBuffers(0, 1, vertexBuffer.GetBufferViewPtr());
            cmdList->DrawInstanced(vertexCount, 1, 0, 0);
        }

        void DrawIndexed(ID3D12GraphicsCommandList* cmdList)
        {
            cmdList->IASetVertexBuffers(0, 1, vertexBuffer.GetBufferViewPtr());
            cmdList->IASetIndexBuffer(indexBuffer.GetBufferViewPtr());
            cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            cmdList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
        }

        void DrawIndexedInstanced(ID3D12GraphicsCommandList* cmdList, UINT instanceCount)
        {
            cmdList->IASetVertexBuffers(0, 1, vertexBuffer.GetBufferViewPtr());
            cmdList->IASetIndexBuffer(indexBuffer.GetBufferViewPtr());
            cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            cmdList->DrawIndexedInstanced(indexCount, instanceCount, 0, 0, 0);
        }
    };

    struct GBufferInstanceData
    {
        DirectX::XMFLOAT4X4 worldMatrix;
        DirectX::XMFLOAT4X4 prevWorldMatrix;
        uint32_t meshIndex;
        uint32_t skinnedOffset;
		DirectX::XMFLOAT2 padding = DirectX::XMFLOAT2(0.0f, 0.0f);
    };

    struct InstanceDataHandle
    {
        StructuredBuffer<GBufferInstanceData> instanceData;

        D3D12_CPU_DESCRIPTOR_HANDLE cpuInstanceHandle{};
        D3D12_GPU_DESCRIPTOR_HANDLE gpuInstanceHandle{};

		uint32_t instanceCount = 0;
    };

    struct MeshDataOffsets
    {
        uint32_t vertexOffset;
        uint32_t indexOffset;
        uint32_t albedoIndex;
        uint32_t normalIndex;
        uint32_t metalRoughnessIndex;
        uint32_t hasTextures;
		uint32_t pad1;
        uint32_t pad2;
    };

    struct MeshDataOffsetsHandle
    {
        StructuredBuffer<MeshDataOffsets> meshDataOffsets;

        D3D12_CPU_DESCRIPTOR_HANDLE cpuOffsetsHandle{};
        D3D12_GPU_DESCRIPTOR_HANDLE gpuOffsetsHandle{};
    };

    struct VertexData
    {
        DirectX::XMFLOAT3 position;
        float padding1 = 0.0f;
        DirectX::XMFLOAT2 uv;
        DirectX::XMFLOAT2 padding2 = DirectX::XMFLOAT2(0.0f, 0.0f);
    };

    struct IndexData
    {
        uint32_t indices;
        DirectX::XMFLOAT3 padding = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    };

    struct IndirectCommand
    {
        // Per-Draw Shader Parameter (Root Constant / CBV)
        // Points to this draw's World Matrix, Material Indices, or Mesh Offset in VRAM
        uint32_t firstInstance;

        // Hardware Draw Parameters
        D3D12_DRAW_INDEXED_ARGUMENTS drawArgs;
    };

    struct IndirectCommandHandle
    {
        StructuredBuffer<IndirectCommand> indirectCommands;

        D3D12_CPU_DESCRIPTOR_HANDLE cpuIndirectCommandHandle{};
        D3D12_GPU_DESCRIPTOR_HANDLE gpuIndirectCommandHandle{};
    };

    struct SharedMeshInfo 
    { 
        uint32_t vertexOffset; 
        uint32_t indexOffset; 
        uint32_t indexCount; 
    };
}
