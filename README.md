# Estuary

I worked on Estuary around 2022–2023 as a side project to learn C++ outside my day-to-day work as a software engineer. I had always had an interest in games. I made a simple 3D renderer in Python using OpenGL years before this, so I decided to try Vulkan. How hard could it be?

It was very hard. The days I spent working to get a simple triangle rendered were... Wow....

The restored renderer draws a rotating, grass-textured icosphere in an SDL2 window. To draw it, the renderer uploads the mesh and texture to GPU memory, records indexed draw commands, and uses Vulkan semaphores and fences to coordinate rendering and presentation. When the window changes size, it rebuilds the swapchain and the resources that depend on it. [Renderer source](src/engine/render/)

The project also includes a console demo of the original entity-component system (ECS). It moves a name component from one character entity to another and shows how that changes which entities the naming system processes. [ECS source](src/world/)

## Build and run

You’ll need CMake 3.20 or newer, a C++20 compiler, and the development packages for Vulkan, SDL2, GLM, fmt, and spdlog. Run these commands from the project root so the demos can find their assets.

```sh
cmake -S . -B build
cmake --build build
./build/estuary             # Vulkan renderer
./build/estuary --demo ecs  # Console demo
```

## Credits

The shaders follow Alexander Overvoorde’s Vulkan Tutorial examples, whose code listings are published under CC0 1.0. [Vulkan Tutorial](https://github.com/Overv/VulkanTutorial#license)

The vendored [stb_image](vendor/stb_image.h) and [TinyObjLoader](vendor/tiny_obj_loader.h) headers carry their original license notices.

## License

Estuary’s original code and documentation are available under the [MIT License](LICENSE). Third-party materials and build dependencies retain their own terms.
