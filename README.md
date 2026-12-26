# xy2d_vulkan
Monolithic \< 1,000 LOC header for the [XY2D VULKAN](https://github.com/Yaazarai/XY2D-VULKAN) library: 72f1629. The original repository exists as a milestone archive.

## TL;DR
Serialized 2D Vulkan Renderer. This renderer is simple and doesn't focus on multi-threaded command buffer rendering and just provides a basic interface for multi-pass rendering to a single managed command buffer with automated synchronization. The goal of this project is to implement a simple and complete serialized but Frame-in-Flight compliant 2D renderer with the ability to query the GPU for rendering timestamps--for accurate in-app GPU profiling (which isn't provided by most simple game engines, Raylib, SDL, GameMaker, etc.).

This method provides 1 frame-in-flight on the GPU and one processing on the CPU using a staggered wait model, where we render a command buffer and then wait for the previous frame to finish rendering and immediately submit the new command buffer to keep the GPU and CPU occupied in parallel. The major benefit of this is that we avoid upkeep and memory usage issues of traditional Frame-In-Flight models which require ping-ponging multi-buffered GPU resources in order to keep rendering in parallel.
