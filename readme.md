# Vulkan PBR Renderer

Graphics Programming 2 - 2025-2026  

**Thymme Mouchrique**
https://github.com/Howest-DAE-GD/gp2-vulkan-renderer-Thymme-Mouchrique.git
---

## Overview

This project is a Vulkan based deferred PBR renderer built in **C++20** for **Windows x64**.

The renderer includes:
- Deferred rendering
- Depth prepass
- Cook-Torrance PBR lighting
- HDR rendering
- Diffuse image-based lighting (IBL)
- Tone mapping
- Directional shadow mapping

The demo scene uses the **glTF 2.0 Sponza** scene.

---

# Features

## Rendering
- Deferred rendering pipeline
- Depth prepass
- G-buffer based lighting
- HDR rendering pipeline
- ACES tone mapping
- Gamma correction

## PBR
- Cook-Torrance BRDF
- GGX normal distribution
- Smith geometry function
- Schlick Fresnel approximation
- glTF metallic-roughness workflow

## Lighting
- Directional light using lux
- Point lights using candela
- Inverse-square attenuation
- Diffuse image-based lighting (IBL)

## Shadows
- Directional shadow mapping
- Percentage Closer Filtering (PCF)

## Scene & Assets
- glTF 2.0 scene loading
- Texture loading with mipmaps
- Normal mapping
- HDR environment map loading

## Extra
- Cinematic camera animation
- Fullscreen toggle
- Debug visualization modes

---

# Controls

| Key | Action |
|---|---|
| WASD | Move camera |
| Mouse | Look around |
| Shift | Move slower |
| F2-F10 | Debug views |
| I / K | Increase / decrease IBL intensity |
| Numpad + / - | Increase / decrease exposure |
| L | Toggle animated sun |
| F10 | Print FPS  |
| F11 | Play cinematic camera |
| F | Toggle fullscreen |

---

# Render Pipeline

## 1. Depth Prepass
The scene is rendered to a depth buffer before the geometry pass.

## 2. Shadow Pass
The scene is rendered from the directional light point of view into a shadow map.

## 3. G-buffer Pass
The renderer stores:
- Albedo
- Normal
- Material data
- World position
- Depth

## 4. Lighting Pass
A fullscreen deferred lighting pass combines:
- Cook-Torrance PBR
- Directional lighting
- Point lighting
- Shadows
- Diffuse IBL

All lighting is calculated in HDR.

## 5. Tonemap Pass
The HDR image is converted to the final LDR swapchain image using:
- Exposure
- ACES tone mapping
- Gamma correction

---

# Project Structure

```text
Project/
├── src/          -> C++ source code
├── shaders/      -> GLSL shader source files
├── resources/    -> Models, textures and HDR assets
```

---

# Build Instructions

## Requirements
- Windows x64
- Vulkan SDK 1.4.341.1
- CMake 3.20+
- Visual Studio 2022

## Build

```bash
git clone https://github.com/Howest-DAE-GD/gp2-vulkan-renderer-Thymme-Mouchrique.git
cd gp2-vulkan-renderer-Thymme-Mouchrique

cmake -B build
cmake --build build --config Release
```

After building, the executable automatically copies:
- compiled shaders
- resources folder

Make sure the Vulkan SDK 1.4.341.1 is installed and available in your environment variables.

---

# Libraries

- Vulkan SDK
- GLFW
- GLM
- tinygltf
- Vulkan Memory Allocator (VMA)
- stb_image

All dependencies are fetched automatically through CMake FetchContent.

---

# Known Limitations

- Only directional shadow maps are implemented
- No point light shadow mapping
- No specular IBL / BRDF LUT
- No temporal anti-aliasing

---

# Technical Notes

- Vulkan dynamic rendering is used instead of traditional render passes
- GPU memory allocations are managed using Vulkan Memory Allocator (VMA)
- Deferred lighting is performed in a fullscreen pass using G-buffer data
- HDR lighting remains in floating-point format until the tonemap pass

---

# Tested Hardware

Tested on:
- NVIDIA RTX 4070
- Vulkan SDK 1.4.341.1

Requires support for:
- Vulkan 1.3+
- Dynamic Rendering
- Synchronization2
- Sampler Anisotropy

---

## Assets
- Sponza glTF scene
- HDRI: circus_arena_4k.hdr

## Author
Thymme Mouchrique
