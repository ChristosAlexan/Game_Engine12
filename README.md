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



https://github.com/user-attachments/assets/b0e6a18f-8b43-4356-986e-035beb5a2fb6





https://github.com/user-attachments/assets/d5d39510-d08e-4ac9-bf8c-2f65f75e6710


<img width="1335" height="1079" alt="Screenshot 2027-01-01 182827" src="https://github.com/user-attachments/assets/87b6ad03-fff7-405d-b64a-2c6ac4039ddc" />



## Ray-tracing (reflections, ambient occlusion, shadows)
<img width="40%" alt="rt_reflections" src="https://github.com/user-attachments/assets/be3a1b4c-2921-403e-aa74-7e8132e3f9e4" /><img width="40%" alt="rt_ao" src="https://github.com/user-attachments/assets/bda24f88-d2f0-4978-b790-6202fd30f868" /><img width="40%" alt="rt_shadows" src="https://github.com/user-attachments/assets/c0fcf9fd-72c0-4021-8066-f2b6830d771b" />



## Build Instructions
1. Clone the repository
2. Run install_deps.bat to download necessary dependencies
3. Use CMake to generate the project files. The path must be [ProjectPath]/build
4. Build in x64 Debug/Release   
