# Experimental 3D Game Engine (Direct3D 12)

This is an **experimental 3D game/graphics engine** built using **Direct3D 12**, with a focus on **modern rendering techniques** and **ECS-based design**.

The engine’s purpose is to serve as a platform for exploring **graphics programming, real-time rendering, and engine architecture**, supporting both **games** and **interactive simulations**.

---

## Current Features
- Entity-Component-System (ECS) architecture using [EnTT](https://github.com/skypjack/entt)  
- Deferred rendering pipeline with Physically Based Rendering (PBR)  
- Skeletal animation support with skinned mesh loading via [tinygltf](https://github.com/syoyo/tinygltf)
- Compute shader skinning
- Bindless textures
- Indirect instanced rendering with ExecuteIndirect for static and skeletal meshes
- JSON-based scene save/load system
- Ray traced shadows, ambient occlusion and reflections for static and skinned meshes using DirectX Raytracing (DXR)
- BLAS refit for animated entities
- GUI using ImGUi for object manipulation
- Physics using [Nvidia PhysX](https://github.com/NVIDIA-Omniverse/PhysX)
- DLSS + DLSS Ray Reconstruction  
---

## Roadmap / Work in Progress
- global illumination (RTXGI)   
- Scene graph for hierarchical transformations  

---

## Project Goals
- Explore **modern rendering techniques** (PBR, ray tracing, IBL, advanced post-processing)  
- Build a **robust ECS-driven architecture** that cleanly separates engine systems  
- Integrate **physics, AI, and audio** to simulate complex real-time environments  
- Create a flexible platform for experimenting with **gameplay and simulation systems**  

---

## Showcase

https://github.com/user-attachments/assets/36488fd3-b378-42e9-8494-3b9753ea06a5

<img width="1666" height="1079" alt="Screenshot 2027-01-02 093803" src="https://github.com/user-attachments/assets/fe38113b-7682-4f11-a22e-b50726a8096f" />


## Ray-tracing (reflections, shadows, ambient occlusion)

<img width="4889" height="1077" alt="combined-image" src="https://github.com/user-attachments/assets/f2387018-a304-4efc-a6b8-54f7a1696df5" />


## Build Instructions
1. Clone the repository
2. Run install_deps.bat to download necessary dependencies
3. Use CMake to generate the project files. The path must be [ProjectPath]/build
4. Build in x64 Debug/Release   
