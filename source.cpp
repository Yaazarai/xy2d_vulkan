// Example implementation:
#define XY2D_VALIDATION
#include ".\XY2D-LIB\xy2d_vulkan.hpp"

#define BITMAP_IMAGE_PATH "./Images/PixelFont_5x8.png"

size_t frameIndex = 0;
xy2d_device vkdevice = {};
xy2d_renderer renderer = {};
std::thread* renderThread;
std::atomic_bool forceHotReload = false;

SDL_Surface* bitmapSurface = VK_NULL_HANDLE;
xy2d_sprite renderSprite, presentSprite;
xy2d_shaderpipe userBrushScene, renderPresent;
xy2d_gpualloc userBrushSceneImage, bitmapImage;

std::vector<xy2d_gpualloc*> gpuAllocations;
std::vector<xy2d_shaderpipe*> gpuShaders;

SDL_Surface* xy2d_load_image(const char* filePath, SDL_PixelFormat pixelFormat) {
	SDL_Surface* temporarySurface = SDL_LoadSurface(filePath);
	if (temporarySurface->format == pixelFormat)
		return temporarySurface;
	SDL_Surface* convertedSurface = SDL_ConvertSurface(temporarySurface, pixelFormat);
	SDL_DestroySurface(temporarySurface);
	return convertedSurface;
}

void HotReloadEvent() {
	userBrushScene = xy2d_shaderpipe_hotreload(userBrushScene);
	renderPresent = xy2d_shaderpipe_hotreload(renderPresent);
	forceHotReload.store(false, std::memory_order_relaxed);
}

void PresentScene(xy2d_cmdbuffer& cmdbuffer, xy2d_gpualloc& swapChainImage) {
	glm::vec2 windowSize = glm::vec2(window.width.load(), window.height.load());
	xy2d_camera windowCamera = xy2d_camera_orthographic(windowSize);
	xy2d_camera sceneCamera = xy2d_camera_orthographic(glm::vec2(userBrushSceneImage.length.width, userBrushSceneImage.length.height));
	
	xy2d_transfer userBrushSceneUBO = { &userBrushScene.uniformBuffer, &sceneCamera, sizeof(xy2d_camera), 0, 0, 0, 0 };
	xy2d_transfer userBrushSceneVB = { &userBrushScene.vertexBuffer, renderSprite.vertices, xy2d_sprite_sizeof(), 0, 0, 0, 0 };
	xy2d_transfer userBrushSceneTXT = { &bitmapImage, bitmapSurface->pixels, bitmapSurface->w * bitmapSurface->h * sizeof(uint32_t), 0, 0, (uint32_t)bitmapSurface->w, (uint32_t)bitmapSurface->h };
	xy2d_transferpass(cmdbuffer, userBrushScene, { userBrushSceneUBO, userBrushSceneVB, userBrushSceneTXT });
	
	std::vector<xy2d_gpualloc*> userBrushSceneImageTargets = { &userBrushSceneImage };
	std::vector<xy2d_gpualloc*> userBrushSceneUniforms = { &userBrushScene.uniformBuffer, &bitmapImage };
	std::vector<glm::ivec3> userBrushSceneDrawCalls = { glm::ivec3(6, 0, 1) };
	glm::ivec4 userBrushSceneRenderArea = { 0, 0, userBrushSceneImage.length.width, userBrushSceneImage.length.height };
	xy2d_shaderpass(cmdbuffer, userBrushScene, userBrushSceneUniforms, userBrushSceneDrawCalls, userBrushSceneImageTargets, userBrushSceneRenderArea);
	
	glm::float32_t width = userBrushSceneImage.length.width;
	glm::float32_t height = userBrushSceneImage.length.height;
	glm::vec2 presentPosition = (windowSize - glm::vec2(width, height)) * glm::vec2(0.5);
	xy2d_sprite presentSprite = xy2d_sprite_create(presentPosition, {width, height});
	xy2d_transfer renderPresentUBO = { &renderPresent.uniformBuffer, &windowCamera, sizeof(xy2d_camera), 0, 0, 0, 0 };
	xy2d_transfer renderPresentVB = { &renderPresent.vertexBuffer, presentSprite.vertices, xy2d_sprite_sizeof(), 0, 0, 0, 0 };
	xy2d_transferpass(cmdbuffer, renderPresent, { renderPresentUBO, renderPresentVB });
	
	std::vector<xy2d_gpualloc*> renderPresentImageTargets = { &swapChainImage };
	std::vector<xy2d_gpualloc*> renderPresentUniforms = { &renderPresent.uniformBuffer, &userBrushSceneImage };
	std::vector<glm::ivec3> renderPresentDrawCalls = { glm::ivec3(6, 0, 1) };
	glm::ivec4 renderPresentRenderArea = { 0, 0, swapChainImage.length.width, swapChainImage.length.height };
	xy2d_shaderpass(cmdbuffer, renderPresent, renderPresentUniforms, renderPresentDrawCalls, renderPresentImageTargets, renderPresentRenderArea);
	
	if (forceHotReload.load(std::memory_order_relaxed))
		renderer.forceHotReload = VK_SUCCESS;
}

void RenderScene() {
	for(;xy2d_window_get_isopen(); frameIndex ++) {
		xy2d_renderer_frame_present(renderer);
		
		#if XY2D_VALIDATION
			glm::float64_t frameStart = renderer.frameTimeStamps.front();
			glm::float64_t frameEnd = renderer.frameTimeStamps.back();
			std::cout << "FRAME[" << frameIndex++ << "] - " << renderer.frameTimeStamps.size() << " - " << (frameEnd - frameStart) << "ms" << std::endl;
		#endif
	}
}

void xy2d_window_init() {
	xy2d_window_set_size(1920, 1080);
	vkdevice = xy2d_device_create();
	renderer = xy2d_renderer_create(vkdevice);
	
	std::string defaultVertexShaderPath = "./Shaders/defaultVertexShader.spv";;
	std::string userBrushSceneShaderPath = "./Shaders/userBrushSceneShader.spv";
	std::string renderPresentShaderPath = "./Shaders/renderPresentShader.spv";
	xy2d_shader defaultVertexShader = xy2d_shader_create(defaultVertexShaderPath, XY2D_SHADER_STAGE::VERTEX, { XY2D_SHADER_UNIFORM::UBO });
	xy2d_shader userBrushSceneShader = xy2d_shader_create(userBrushSceneShaderPath, XY2D_SHADER_STAGE::FRAGMENT, { XY2D_SHADER_UNIFORM::SAMPLER });
	xy2d_shader renderPresentShader = xy2d_shader_create(renderPresentShaderPath, XY2D_SHADER_STAGE::FRAGMENT, { XY2D_SHADER_UNIFORM::SAMPLER });
	
	uint32_t stageBufferSize = 1024*1024*128U;
	userBrushScene = xy2d_shaderpipe_create(vkdevice, {defaultVertexShader, userBrushSceneShader}, stageBufferSize, 1024U, 1024U);
		gpuShaders.push_back(&userBrushScene);
	renderPresent = xy2d_shaderpipe_create(vkdevice, {defaultVertexShader, renderPresentShader}, 1024U, 1024U, 1024U);
		gpuShaders.push_back(&renderPresent);
	
	bitmapSurface = xy2d_load_image(BITMAP_IMAGE_PATH, SDL_PIXELFORMAT_BGRA32);
	uint32_t width = static_cast<uint32_t>(bitmapSurface->w);
	uint32_t height = static_cast<uint32_t>(bitmapSurface->h);
	
	bitmapImage = xy2d_gpualloc_create(vkdevice, XY2D_GPUALLOC_TYPE::ATTACHMENT, {width, height}, VK_FALSE, VK_FORMAT_B8G8R8A8_UNORM);
		gpuAllocations.push_back(&bitmapImage);
	userBrushSceneImage = xy2d_gpualloc_create(vkdevice, XY2D_GPUALLOC_TYPE::ATTACHMENT, {width*6, height*6}, VK_FALSE);
		gpuAllocations.push_back(&userBrushSceneImage);
	
	renderSprite = xy2d_sprite_create({0, 0}, {width*6, height*6});
	presentSprite = xy2d_sprite_create({0, 0}, {width*6, height*6});
	
	xy2d_invoker_hook(renderer.renderEvent, xy2d_callback_create(PresentScene));
	xy2d_invoker_hook(renderer.hotReloadEvent, xy2d_callback_create(HotReloadEvent));
	renderThread = new std::thread([](){ RenderScene(); });
}

void xy2d_window_quit(void* appstate, SDL_AppResult result) {
	if (renderThread != VK_NULL_HANDLE) {
		renderThread->join();
		delete renderThread;
	}
	
	xy2d_device_waitidle(vkdevice);
	for(xy2d_gpualloc* alloc : gpuAllocations) xy2d_gpualloc_destroy(*alloc);
	for(xy2d_shaderpipe* shader : gpuShaders) xy2d_shaderpipe_destroy(*shader);
	SDL_DestroySurface(bitmapSurface);
	xy2d_renderer_destroy(renderer);
	xy2d_device_destroy(vkdevice);
}

SDL_AppResult xy2d_window_event(void*, SDL_Event* event, SDL_AppResult result, const bool* keystates) { return result; }
