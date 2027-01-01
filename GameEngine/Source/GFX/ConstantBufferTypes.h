#pragma once
#include <DirectXMath.h>

/************ VERTEX SHADERS *******************/
struct CB_VS_SimpleShader
{
	DirectX::XMFLOAT4X4 worldMatrix;
	DirectX::XMFLOAT4X4 viewMatrix;
	DirectX::XMFLOAT4X4 projectionMatrix;
	DirectX::XMFLOAT4X4 prevViewProjMatrix;
	DirectX::XMFLOAT4X4 viewProjNoJitterMatrix;
};
struct CB_VS_Per_Object_Shader
{
	DirectX::XMFLOAT4X4 worldMatrix;
	uint32_t vertexCount;
	bool HasAnim;
	uint32_t meshDataIndex;
	uint32_t padding1 = 0;
};


/************ PIXEL SHADERS *******************/
struct CB_PS_SimpleShader
{
	DirectX::XMFLOAT4 color;
	DirectX::XMFLOAT4 lightPos;
};

struct CB_PS_Material
{
	DirectX::XMFLOAT4 color;
	float roughness;
	float metalness;
	uint32_t hasTextures;
	uint32_t useAlbedo;
	uint32_t useNormals;
	uint32_t useRoughnessMetal;
	uint32_t meshDataIndex;
	uint32_t bDrawIndirect;
	uint32_t padding[2];
};

struct CB_Shader_Camera
{
	DirectX::XMFLOAT3 cameraPos;
	float padding1;
	DirectX::XMFLOAT2 screenSize;
	float padding2;
};

struct CB_PS_PBR
{
	float mip_roughness;
	DirectX::XMFLOAT3 ambientColor;
	DirectX::XMFLOAT4 exposureGamma;
};

struct CB_SHADER_LIGHTS
{
	uint32_t totalLights;
	DirectX::XMFLOAT3 padding3;
};

struct CB_SHADER_POSTPROCESS
{
	DirectX::XMFLOAT2 invScreenSize;
	float contrastThreshold = 0.04f;
	float blendStrength = 0.5f;
	float blendFactor = 0.1f;
	float historyValid = 0.0f;
	DirectX::XMFLOAT2 padding = DirectX::XMFLOAT2(0.0f, 0.0f);
};

/************ COMPUTE SHADERS *******************/
struct CB_CS_AnimationShader
{
	DirectX::XMFLOAT4X4 skinningMatrix[100];
	uint32_t vertexCount;
	uint32_t outputOffset;
	uint32_t padding[2] = { 0,0};
};

/************ RAYTRACING SHADERS *******************/
struct CB_RT_MeshData
{
	uint32_t totalVertices;
	uint32_t totalIndices;
	uint32_t totalEntities;
	float padding = 0.0f;
};

struct CB_AO_Data
{
	float AORadius = 0.2f;
	float NormalBias = 0.0f;
	uint32_t OutputSlice = 0;
	int32_t SampleCount = 1;
	uint32_t frameIndex = 0;
	uint32_t padding1 = 0;
	uint32_t padding2 = 0;
};

struct CB_Reflections_Data
{
	uint32_t frameIndex = 0;
	uint32_t padding1 = 0;
	uint32_t padding2 = 0;
	uint32_t padding3 = 0;
};

struct CB_Shadows_Data
{
	uint32_t frameIndex = 0;
	uint32_t shadowSamples = 1;
	float pointSpotLightRadius = 0.025f;
	float directionalAngularRadius = 0.01f;
};

