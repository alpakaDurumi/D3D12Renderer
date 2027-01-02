# D3D12Renderer

A custom 3D rendering engine built from scratch with **Direct3D 12**, **C++17** and **Win32 API**, with an **ImGui**-based scene editor.

The goal of this project is to implement rendering techniques with a modern graphics API (Direct3D 12) and, through that, to understand how it works at a low level. It also includes a simple editor for composing scenes.

![preview](./screenshots/1.png)

## Features

### Graphics

- Deferred and forward rendering
- Dynamic lights and shadows
    - Directional light (cascaded shadow maps)
    - Point light (cube shadow map)
    - Spot light
    - PCF (Percentage-Closer Filtering) soft shadows
- Parallax occlusion mapping
- Physically Based Rendering (Cook-Torrance reflectance model)
- Selection outline
- Render graph (pass dependency declarations, automatic resource barriers)
- HDR pipeline (FP16 render target) with ACES filmic tone mapping ([Narkowicz fit](https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/))

### Editor

- Scene hierarchy and inspector
- Editor camera (orbit, pan, dolly)
- Entity picking and multi-selection
- Runtime creation and removal of entities
- Content browser for viewing assets

## Used

### Packages

| Package                  | Version         |
| ------------------------ | --------------- |
| directxmath              | 2024.10.15.1    |
| directxtex_desktop_win10 | 2025.10.28.1    |
| Microsoft.Direct3D.D3D12 | 1.717.1-preview |
| Microsoft.Direct3D.DXC   | 1.8.2505.32     |
| WinPixEventRuntime       | 1.0.240308001   |

### Included files or codes

- [ImGui](https://github.com/ocornut/imgui)
- [DDSTextureLoader12](https://github.com/microsoft/DirectXTex/tree/main/DDSTextureLoader) from DirectXTex
- [ThrowIfFailed](https://github.com/Microsoft/DirectXTK/wiki/ThrowIfFailed)
- [GetLatestWinPixGpuCapturerPath_Cpp17](https://devblogs.microsoft.com/pix/taking-a-capture/)

### Assets

- https://ambientcg.com/a/PavingStones150

## Build

### Prerequisites

- CMake 3.26+
- Windows SDK
- Visual Studio 2022 Build Tools with the "Desktop development with C++" workload
- Microsoft Visual C++ Redistributable (x64)
- LLVM, Ninja (If you use provided presets)
- This project uses the **preview release** of the D3D12 Agility SDK to use *Enhanced Barriers*, and it can only be loaded when **Windows Developer Mode** is enabled. To enable Developer Mode, open Settings and search for 'Developer Mode', then turn it on.
- Download assets from [here](https://drive.google.com/drive/folders/1CGZupYVKDUj7CQFzVJCZiTwuaJ--kPri?usp=sharing) and copy `assets` folder to repo root directory.

### Quick start

```bash
cmake --preset default
cmake --build build --config=Release
```

- Configure with one of the config presets below, then build `Debug` or `Release`
- You can also use any generator or compiler for your preference

### Configure presets

| Preset    | Options enabled                                     |
| --------- | --------------------------------------------------- |
| `default` | (none)                                              |
| `dev`     | `ENGINE_DEBUG_LAYER`                                |
| `dev-gbv` | `ENGINE_DEBUG_LAYER`, `ENGINE_GPU_BASED_VALIDATION` |
| `pix`     | `ENGINE_SHADER_DEBUG`, `ENGINE_PIX`                 |

- All provided configure presets use `Ninja Multi-Config` + `clang-cl`

> I've also made **build presets** for *CMake Tools* users

### Options

- All options default to `OFF` and are independent of the build configuration (Debug/Release)
- The presets above bundle common sets
- You can also set any combination at configure time:

```bash
cmake --preset default -DENGINE_DEBUG_LAYER=ON -DENGINE_PIX=ON
```

| Option                        | Effect                                                                                 |
| ----------------------------- | -------------------------------------------------------------------------------------- |
| `ENGINE_DEBUG_LAYER`          | Enables the D3D12/DXGI debug layer and info-queues                                     |
| `ENGINE_GPU_BASED_VALIDATION` | Enables GPU-based validation (GBV). It only works when `ENGINE_DEBUG_LAYER` is enabled |
| `ENGINE_SHADER_DEBUG`         | Compiles shaders without optimization and with debug info, emits PDBs                  |
| `ENGINE_PIX`                  | Enables WinPixEventRuntime markers for PIX captures                                    |

## References

- [Direct3D 12 graphics - Microsoft Learn](https://learn.microsoft.com/en-us/windows/win32/direct3d12/direct3d-12-graphics)
- [DirectX-Specs](https://microsoft.github.io/DirectX-Specs/)
- [Microsoft's DirectX-Graphics-Samples](https://github.com/microsoft/DirectX-Graphics-Samples)
- [Learning DirectX 12 series by 3Dgep (Jeremiah van Oosten)](https://www.3dgep.com/category/graphics-programming/directx/)
- [DXC guide](https://github.com/microsoft/DirectXShaderCompiler/wiki/Using-dxc.exe-and-dxcompiler.dll)
- [Game Engine Architecture by Jason Gregory](https://www.gameenginebook.com/)
- Detail about
    - The wiki page of DirectXTK repo has good explanations.
    - [ComPtr](https://github.com/Microsoft/DirectXTK/wiki/ComPtr)

## Code style

- C++: formatted with [clang-format](https://clang.llvm.org/docs/ClangFormat.html) using `.clang-format`
- CMake: formatted with [gersemi](https://github.com/BlankSpruce/gersemi)
