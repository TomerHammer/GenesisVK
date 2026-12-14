# GenesisVK

GenesisVK is a real-time Vulkan terrain renderer written in C++20, with shaders written in Slang. Fly over a procedural landscape and change its shape, view distance, and mesh density as it renders.

[![GenesisVK release demo (1:07) showing solid and wireframe terrain](assets/docs/genesisvk-v0.1.0-readme-cover.jpg)](assets/docs/genesisvk-v0.1.0-release-demo.mp4?raw=1)

## What’s in v0.1.0

- **Procedural terrain.** Adjust feature size for broader or tighter landforms and height scale for flatter or steeper terrain.
- **Distance-based tessellation.** Switch to wireframe to see how mesh density changes with distance. Adjust patch count and use **Side length** to change how far the landscape extends before it fades into the horizon.
- **Interactive exploration.** Fly with a ground-clamped camera, toggle the orientation axes, and tune the renderer live in Dear ImGui.

| Control | Action |
| --- | --- |
| Hold right mouse button and move the mouse | Look around |
| **W**, **A**, **S**, **D** while holding right mouse button | Fly forward, left, back, and right |
| **Q**, **E** while holding right mouse button | Descend and climb |
| **Shift** while moving | Fly faster |
| **M** | Toggle the settings menu |

## Run on Windows

Download the Windows x64 ZIP from [Releases](https://github.com/TomerHammer/GenesisVK/releases), extract the entire archive, and launch `GenesisVK.exe`. Keep the `assets` directory beside the executable. Use a current graphics driver, a Vulkan 1.3 or newer GPU with tessellation support, and the Microsoft Visual C++ x64 Redistributable. Wireframe also requires non-solid fill support.

### Build from source

Install Git, Visual Studio with **Desktop development with C++**, CMake 3.21 or newer, Ninja, and a Vulkan SDK with Vulkan 1.4 headers and `slangc`. Open **x64 Native Tools Command Prompt for Visual Studio**, then run:

```cmd
git clone --recurse-submodules https://github.com/TomerHammer/GenesisVK.git
cd GenesisVK
cmake -S . -B out/build/x64-Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
cmake --build out/build/x64-Release --target GenesisVK
.\out\build\x64-Release\GenesisVK.exe
```

For an existing clone, run `git submodule update --init --recursive` before configuring. CMake builds the Slang shader automatically and places it beside the executable under `assets/spir-v`. You can also open the repository folder in Visual Studio as a CMake project and select **GenesisVK.exe** as the startup target.

To create the Windows release ZIP after building, run `cpack --config out/build/x64-Release/CPackConfig.cmake -B out/packages`.

## How it works

The terrain and axes record their draws as separate modules. The terrain’s Slang tessellation stages refine patches based on camera distance, and the CPU camera controller shares the terrain height function with the shader to keep the camera above ground.

## Roadmap

| Milestone | Focus |
| --- | --- |
| **0.1.0** | Interactive procedural terrain with adaptive tessellation and live controls |
| **0.2.0** | Directional sunlight, terrain normals, and shadow mapping |
| **0.3.0** | glTF 2.0 mesh and scene loading to place models in the landscape |
| **0.4.0** | Textured terrain with slope- and height-based blending, plus metallic-roughness PBR materials for terrain and glTF models |
| **Later** | Larger scenes through terrain streaming and Vulkan ray-tracing experiments for shadows and reflections |

## About me

I’m [Tomer Hammer](https://github.com/TomerHammer), a computer science student at the Technion and a 3D graphics software developer. I started GenesisVK to learn Vulkan by building a renderer from scratch, from swapchains and GPU resources to terrain generation and tessellation.

## License

[MIT](LICENSE). GLFW, GLM, and Dear ImGui are pinned Git submodules in `external/` and retain their own licenses.
