#pragma once
#ifndef __XY2D_ENGINE
#define __XY2D_ENGINE
	#define XY2D_VALIDATION defined(_DEBUG)
	
	#define GLM_FORCE_RADIANS
	#define GLM_FORCE_LEFT_HANDED
	#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
	#include <glm/glm.hpp>
	#include <glm/ext.hpp>
	
	#define SDL_MAIN_USE_CALLBACKS
	#include <SDL3/SDL.h>
	#include <SDL3/SDL_main.h>
	#include <SDL3/SDL_vulkan.h>
	
	#define VMA_IMPLEMENTATION
	#define VMA_DEBUG_GLOBAL_MUTEX XY2D_VALIDATION
	#define VMA_USE_STL_CONTAINERS VK_TRUE
	#define VMA_RECORDING_ENABLED (!XY2D_VALIDATION)
	#include <vma/vk_mem_alloc.h>
	
	#define VK_LAYER_KHRONOS_EXTENSION_NAME "VK_LAYER_KHRONOS_validation"
	#define XY2D_ENGINE_VERSION VK_API_VERSION_1_4
	#define XY2D_ENGINE_NAME "XY2D_ENGINE"
	#include <vulkan/vulkan.h>
	#include <vulkan/utility/vk_format_utils.h>
	
	#ifndef XY2D_BUFFERED_IMAGES
		#define XY2D_BUFFERED_IMAGES 3U
	#endif
	#ifndef XY2D_CMDBUFFER_COUNT
		#define XY2D_CMDBUFFER_COUNT 64U
	#endif
	#ifndef XY2D_TIMESTAMPS_COUNT
		#define XY2D_TIMESTAMPS_COUNT 256U
	#endif
	
	#include <thread>
	#include <fstream>
	#include <iostream>
	#include <string>
	#include <vector>
	#include <functional>
	#include <utility>
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	template<typename EF, typename T, typename... VKArgs>
	void xy2d_enumerate(std::vector<T>& enumData, EF enumerateFunction, VKArgs... vkargs) {
		uint32_t count = 0;
		enumerateFunction(vkargs..., &count, VK_NULL_HANDLE);
		enumData.resize(count);
		enumerateFunction(vkargs..., &count, enumData.data());
	}
	
	VkResult xy2d_debugger_create(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger) {
		auto create = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
		return (create != VK_NULL_HANDLE)? create(instance, pCreateInfo, pAllocator, pDebugMessenger) : VK_ERROR_INITIALIZATION_FAILED;
	}
	
	VkResult xy2d_debugger_destroy(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator) {
		auto destroy = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
		if (destroy != VK_NULL_HANDLE) destroy(instance, debugMessenger, pAllocator);
		return (destroy != VK_NULL_HANDLE)? VK_SUCCESS : VK_ERROR_INITIALIZATION_FAILED;
	}
	
	VKAPI_ATTR VkBool32 VKAPI_CALL xy2d_debugger_callback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
		std::cout << "xy2d-engine: Validation Layer: " << pCallbackData->pMessage << std::endl;
		return (messageSeverity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)? VK_TRUE : VK_FALSE;
	}
	
	#define VK_EXTFN_LIST(LIST) \
		LIST(vkCreateShadersEXT) \
		LIST(vkDestroyShaderEXT) \
		LIST(vkCmdBindShadersEXT) \
		LIST(vkCmdSetColorWriteEnableEXT) \
		LIST(vkCmdSetColorBlendEnableEXT) \
		LIST(vkCmdSetColorBlendEquationEXT) \
		LIST(vkCmdSetColorWriteMaskEXT) \
		LIST(vkCmdSetDepthClampEnableEXT) \
		LIST(vkCmdSetVertexInputEXT) \
		LIST(vkCmdSetPolygonModeEXT) \
		LIST(vkCmdSetRasterizationSamplesEXT) \
		LIST(vkCmdSetSampleMaskEXT) \
		LIST(vkCmdSetAlphaToCoverageEnableEXT)
	
	#define VK_EXTFN(FN) PFN_##FN FN##XY2D = VK_NULL_HANDLE;
		VK_EXTFN_LIST(VK_EXTFN)
	#undef VK_EXTFN

	#define VK_EXTFN(FN) FN##XY2D = (PFN_##FN)vkGetInstanceProcAddr(instance, #FN); if (!FN##XY2D) return VK_ERROR_FEATURE_NOT_PRESENT;
		VkResult xy2d_device_render_callbacks(VkInstance instance) { VK_EXTFN_LIST(VK_EXTFN) return VK_SUCCESS; }
	#undef VK_EXTFN
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	struct xy2d_window {
		SDL_Window* handle = VK_NULL_HANDLE;
		std::atomic_uint32_t width = 0;
		std::atomic_uint32_t height = 0;
		std::atomic_uint32_t minWidth = 640U;
		std::atomic_uint32_t minHeight = 480U;
		std::atomic_uint32_t openState = VK_TRUE;
	} window;
	
	void xy2d_window_quit(void*, SDL_AppResult);
	void xy2d_window_init();
	SDL_AppResult xy2d_window_event(void*, SDL_Event*, SDL_AppResult, const bool*);
	
	uint32_t xy2d_window_get_isopen() { return window.openState.load(std::memory_order_relaxed); }
	uint32_t xy2d_window_get_width() { return window.width.load(std::memory_order_relaxed); }
	uint32_t xy2d_window_get_height() { return window.height.load(std::memory_order_relaxed); }
	bool     xy2d_window_set_size(uint32_t w, uint32_t h) { return SDL_SetWindowSize(window.handle, w, h); }
	
	static void SDL_AppQuit(void* appstate, SDL_AppResult result) {
		xy2d_window_quit(appstate, result);
		SDL_DestroyWindow(window.handle);
	}
	
	static SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
		SDL_SetAppMetadata("xy2d engine (SDL3)", "1.0", VK_NULL_HANDLE);
		if (!SDL_Init(SDL_INIT_VIDEO)) return SDL_APP_FAILURE;
		
		window.width.store((xy2d_window_get_width() > 0U)? xy2d_window_get_width() : 640U, std::memory_order_relaxed);
		window.height.store((xy2d_window_get_height() > 0U)? xy2d_window_get_height() : 480U, std::memory_order_relaxed);
		window.handle = SDL_CreateWindow("xy2d engine", window.width, window.height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
		
		SDL_SetWindowMinimumSize(window.handle, window.minWidth, window.minHeight);
		xy2d_window_init();
		return (window.handle != VK_NULL_HANDLE)? SDL_APP_CONTINUE : SDL_APP_FAILURE;
	}
	
	static SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
		SDL_AppResult result = (event->type == SDL_EVENT_QUIT || event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
		if (result == SDL_APP_SUCCESS) window.openState.store(VK_FALSE, std::memory_order_relaxed);
		
		int width, height;
		SDL_GetWindowSizeInPixels(window.handle, &width, &height);
		window.width.store(static_cast<uint32_t>(width), std::memory_order_relaxed);
		window.height.store(static_cast<uint32_t>(height), std::memory_order_relaxed);
		const bool* keystates = SDL_GetKeyboardState(VK_NULL_HANDLE);
		return xy2d_window_event(appstate, event, result, keystates);
	}
	
	static SDL_AppResult SDL_AppIterate(void* appstate) { return SDL_APP_CONTINUE; }
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	template<typename... A>
	struct xy2d_callback {
		size_t hash;
		std::function<void(A...)> bound;
	};
	
	template<typename... A>
	struct xy2d_invoker {
		std::vector<xy2d_callback<A...>> callbacks;
	};
	
	template<typename... A>
	xy2d_callback<A...> xy2d_callback_create(void (*func)(A...)) { return { .hash = std::function<void(A...)>(func).target_type().hash_code(), .bound = func }; }
	
	template<typename... A>
	void xy2d_callback_invoke(xy2d_callback<A...>& callback, A... args) { callback.bound(static_cast<A&&>(args)...); }
	
	template<typename... A>
	void xy2d_invoker_hook(xy2d_invoker<A...>& invoker, const xy2d_callback<A...> cb) { invoker.callbacks.push_back(cb); }
	
	template<typename... A>
	void xy2d_invoker_invoke(xy2d_invoker<A...>& invk, A... args) { for (auto& cb : invk.callbacks) xy2d_callback_invoke<A...>(cb, static_cast<A&&>(args)...); }
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	const char* deviceExtensions [] = {
		VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
		VK_EXT_SHADER_OBJECT_EXTENSION_NAME,
		VK_EXT_COLOR_WRITE_ENABLE_EXTENSION_NAME,
		VK_EXT_VERTEX_INPUT_DYNAMIC_STATE_EXTENSION_NAME,
		VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME,
		VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME,
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		VK_KHR_UNIFIED_IMAGE_LAYOUTS_EXTENSION_NAME,
		VK_EXT_HOST_QUERY_RESET_EXTENSION_NAME,
	};
	
	struct xy2d_device {
		VkInstance instance = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT debugger = VK_NULL_HANDLE;
		VmaAllocator allocator = VK_NULL_HANDLE;
		VkPhysicalDevice physical = VK_NULL_HANDLE;
		VkDevice logical = VK_NULL_HANDLE;
		VkQueue renderQueue = VK_NULL_HANDLE;
		VkSurfaceKHR surface = VK_NULL_HANDLE;
		VkPhysicalDeviceProperties2 properties = {};
		uint32_t queueFamily = 0U;
		float_t queuePriority = 1.0f;
		VkResult initialized = VK_ERROR_INITIALIZATION_FAILED;
	};
	
	VkResult xy2d_device_waitidle(xy2d_device device) { return vkDeviceWaitIdle(device.logical); }
	
	void xy2d_device_destroy(xy2d_device& vkdevice) {
		if (vkdevice.allocator != VK_NULL_HANDLE) vmaDestroyAllocator(vkdevice.allocator);
		if (vkdevice.logical != VK_NULL_HANDLE) vkDestroyDevice(vkdevice.logical, VK_NULL_HANDLE);
		if (vkdevice.surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(vkdevice.instance, vkdevice.surface, VK_NULL_HANDLE);
		if (vkdevice.debugger != VK_NULL_HANDLE) xy2d_debugger_destroy(vkdevice.instance, vkdevice.debugger, VK_NULL_HANDLE);
		if (vkdevice.instance != VK_NULL_HANDLE) vkDestroyInstance(vkdevice.instance, VK_NULL_HANDLE);
	}
	
	VkResult xy2d_device_instance(xy2d_device& vkdevice) {
		uint32_t extensionCount = 0;
		const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
		std::vector<const char*> instanceExtensions = std::vector<const char*>( extensions, extensions + extensionCount);
		instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		
		const char* validationLayers[] = { VK_LAYER_KHRONOS_EXTENSION_NAME };
		VkApplicationInfo applicationCreateInfo = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .pEngineName = XY2D_ENGINE_NAME, .engineVersion = XY2D_ENGINE_VERSION, .pApplicationName = XY2D_ENGINE_NAME, .applicationVersion = XY2D_ENGINE_VERSION, .apiVersion = XY2D_ENGINE_VERSION };
		VkInstanceCreateInfo createInfo = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &applicationCreateInfo, .enabledLayerCount = 1U, .ppEnabledLayerNames = validationLayers, .enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size()), .ppEnabledExtensionNames = instanceExtensions.data() };
		VkResult result = vkCreateInstance(&createInfo, VK_NULL_HANDLE, &vkdevice.instance);
		
		#if XY2D_VALIDATION
			VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = { .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT, .pfnUserCallback = xy2d_debugger_callback, .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT, .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT };
			result = xy2d_debugger_create(vkdevice.instance, &debugCreateInfo, VK_NULL_HANDLE, &vkdevice.debugger);
		#endif
		return (SDL_Vulkan_CreateSurface(window.handle, vkdevice.instance, VK_NULL_HANDLE, &vkdevice.surface))? VK_SUCCESS : result;
	}
	
	VkDeviceSize xy2d_device_get_heaprank(VkPhysicalDevice physical) {
		VkPhysicalDeviceMemoryProperties memoryProperties;
		vkGetPhysicalDeviceMemoryProperties(physical, &memoryProperties);
		
		VkDeviceSize localHeapsize = 0;
		for(size_t i = 0; i < memoryProperties.memoryHeapCount; i++)
			if (memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) localHeapsize += memoryProperties.memoryHeaps[i].size;
		return localHeapsize;
	}
	
	VkResult xy2d_device_logical(xy2d_device& vkdevice) {
		std::vector<VkPhysicalDevice> devices;
		xy2d_enumerate(devices, vkEnumeratePhysicalDevices, vkdevice.instance);
		std::sort(devices.begin(), devices.end(), [](auto A, auto B) { return xy2d_device_get_heaprank(A) >= xy2d_device_get_heaprank(B); });
		
		vkdevice.physical = (devices.size() > 0)? devices.front() : VK_NULL_HANDLE;
		if (vkdevice.physical == VK_NULL_HANDLE) return VK_ERROR_DEVICE_LOST;
		
		std::vector<VkQueueFamilyProperties> queueFamilies;
		xy2d_enumerate(queueFamilies, vkGetPhysicalDeviceQueueFamilyProperties, vkdevice.physical);
		
		VkQueueFlags requiredFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT;
		for (VkBool32 qp = 0, i = 0; i < queueFamilies.size(); vkdevice.queueFamily = i++)
			if (vkGetPhysicalDeviceSurfaceSupportKHR(vkdevice.physical, i, vkdevice.surface, &qp) == VK_SUCCESS)
				if (qp && queueFamilies[i].timestampValidBits && ((queueFamilies[i].queueFlags & requiredFlags) == requiredFlags)) break;
		
		vkdevice.properties = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
		vkGetPhysicalDeviceProperties2(vkdevice.physical, &vkdevice.properties);
		
		VkPhysicalDeviceFeatures physicalDeviceFeatures = {};
		VkPhysicalDeviceHostQueryResetFeatures hostQueryResetFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_QUERY_RESET_FEATURES, .hostQueryReset = VK_TRUE };
		VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingCreateInfo = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES, .dynamicRendering = VK_TRUE, .pNext = &hostQueryResetFeatures };
		VkPhysicalDeviceColorWriteEnableFeaturesEXT dynamicColorWriteFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COLOR_WRITE_ENABLE_FEATURES_EXT, .colorWriteEnable = VK_TRUE, .pNext = &dynamicRenderingCreateInfo };
		VkPhysicalDeviceExtendedDynamicState2FeaturesEXT dynamicFeautures2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT, .extendedDynamicState2 = VK_TRUE, .extendedDynamicState2LogicOp = VK_TRUE, .pNext = &dynamicColorWriteFeatures };
		VkPhysicalDeviceExtendedDynamicState3FeaturesEXT dynamicFeautures3 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, .extendedDynamicState3DepthClampEnable = VK_TRUE, .extendedDynamicState3PolygonMode = VK_TRUE, .extendedDynamicState3RasterizationSamples = VK_TRUE, .extendedDynamicState3SampleMask = VK_TRUE, .extendedDynamicState3AlphaToOneEnable = VK_TRUE, .extendedDynamicState3ColorBlendEnable = VK_TRUE, .extendedDynamicState3ColorBlendEquation = VK_TRUE, .pNext = &dynamicFeautures2 };
		VkPhysicalDeviceShaderObjectFeaturesEXT shaderObjectFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT, .shaderObject = VK_TRUE, .pNext = &dynamicFeautures3 };
		VkPhysicalDeviceSynchronization2Features enableSync2Features = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES, .synchronization2 = VK_TRUE, .pNext = &shaderObjectFeatures };
		VkDeviceQueueCreateInfo queueCreateInfo = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = vkdevice.queueFamily, .queueCount = 1U, .pQueuePriorities = &vkdevice.queuePriority };
		
		VkDeviceCreateInfo deviceCreateInfo = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1U, .pQueueCreateInfos = &queueCreateInfo, .enabledExtensionCount = static_cast<uint32_t>(sizeof(deviceExtensions) / sizeof(deviceExtensions[0])), .ppEnabledExtensionNames = deviceExtensions, .pEnabledFeatures = &physicalDeviceFeatures, .pNext = &enableSync2Features };
		VkResult result = vkCreateDevice(vkdevice.physical, &deviceCreateInfo, VK_NULL_HANDLE, &vkdevice.logical);
		if (result != VK_SUCCESS) return result;
		
		VmaAllocatorCreateInfo allocatorCreateInfo { .vulkanApiVersion = XY2D_ENGINE_VERSION, .physicalDevice = vkdevice.physical, .device = vkdevice.logical, .instance = vkdevice.instance };
		return vmaCreateAllocator(&allocatorCreateInfo, &vkdevice.allocator);
	}
	
	xy2d_device xy2d_device_create() {
		xy2d_device vkdevice = {};
		vkdevice.initialized = xy2d_device_instance(vkdevice);
		vkdevice.initialized = (vkdevice.initialized == VK_SUCCESS)? xy2d_device_logical(vkdevice) : vkdevice.initialized;
		vkdevice.initialized = (vkdevice.initialized == VK_SUCCESS)? xy2d_device_render_callbacks(vkdevice.instance) : vkdevice.initialized;
		vkGetDeviceQueue(vkdevice.logical, vkdevice.queueFamily, 0, &vkdevice.renderQueue);
		return vkdevice;
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	enum class XY2D_GPUALLOC_LAYOUT {
		UNINITIALIZED = VK_IMAGE_LAYOUT_UNDEFINED,
		GENERAL = VK_IMAGE_LAYOUT_GENERAL,
		PRESENT_SRCKHR = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
	};
	
	enum class XY2D_GPUALLOC_TYPE {
		VERTEX, UNIFORM, STAGING, SWAPCHAIN, ATTACHMENT, STORAGE
	};
	
	struct xy2d_gpualloc {
		xy2d_device* vkdevice = VK_NULL_HANDLE;
		VmaAllocation memory = VK_NULL_HANDLE;
		VkBuffer buffer = VK_NULL_HANDLE;
		VkImage image = VK_NULL_HANDLE;
		VkImageView view = VK_NULL_HANDLE;
		VkSampler sampler = VK_NULL_HANDLE;
		
		VmaAllocationInfo description;
		VkExtent2D length;
		XY2D_GPUALLOC_TYPE type;
		XY2D_GPUALLOC_LAYOUT layout = XY2D_GPUALLOC_LAYOUT::UNINITIALIZED;
		VkFormat rgbaFormat = VK_FORMAT_B8G8R8A8_UNORM;
		VkColorComponentFlags rgbaWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		VkSamplerAddressMode addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		VkBool32 lerpFilter = VK_FALSE;
		VkResult initialized = VK_ERROR_INITIALIZATION_FAILED;
	};
	
	VkColorComponentFlags xy2d_gpualloc_colorflags(VkFormat format) {
		return (vkuFormatHasRed(format) ? VK_COLOR_COMPONENT_R_BIT : 0) | (vkuFormatHasGreen(format) ? VK_COLOR_COMPONENT_G_BIT : 0)
		| (vkuFormatHasBlue(format)  ? VK_COLOR_COMPONENT_B_BIT : 0) | (vkuFormatHasAlpha(format) ? VK_COLOR_COMPONENT_A_BIT : 0);
	}
	
	void xy2d_gpualloc_destroy(xy2d_gpualloc& gpualloc) {
		if (gpualloc.type == XY2D_GPUALLOC_TYPE::VERTEX || gpualloc.type == XY2D_GPUALLOC_TYPE::UNIFORM || gpualloc.type == XY2D_GPUALLOC_TYPE::STAGING) {
			if (gpualloc.memory != VK_NULL_HANDLE) vmaDestroyBuffer(gpualloc.vkdevice->allocator, gpualloc.buffer, gpualloc.memory);
		} else {
			if (gpualloc.type != XY2D_GPUALLOC_TYPE::SWAPCHAIN && gpualloc.image != VK_NULL_HANDLE) vmaDestroyImage(gpualloc.vkdevice->allocator, gpualloc.image, gpualloc.memory);
			if (gpualloc.sampler != VK_NULL_HANDLE) vkDestroySampler(gpualloc.vkdevice->logical, gpualloc.sampler, VK_NULL_HANDLE);
			if (gpualloc.view != VK_NULL_HANDLE) vkDestroyImageView(gpualloc.vkdevice->logical, gpualloc.view, VK_NULL_HANDLE);
		}
	}
	
	VkResult xy2d_gpualloc_allocate(xy2d_gpualloc& gpualloc) {
		if (gpualloc.type == XY2D_GPUALLOC_TYPE::VERTEX || gpualloc.type == XY2D_GPUALLOC_TYPE::UNIFORM || gpualloc.type == XY2D_GPUALLOC_TYPE::STAGING) {
			VmaAllocationCreateFlags flags = 0x00000000U;
			VkBufferUsageFlags usage = 0x00000000U;
			
			switch (gpualloc.type) {
				case XY2D_GPUALLOC_TYPE::VERTEX: usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT; break;
				case XY2D_GPUALLOC_TYPE::UNIFORM: usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT; break;
				case XY2D_GPUALLOC_TYPE::STAGING:
					usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
					flags |= VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
				break;
			}
			
			VkBufferCreateInfo bufCreateInfo = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = gpualloc.length.width, .usage = usage };
			VmaAllocationCreateInfo allocCreateInfo { .usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST, .flags = flags };
			return gpualloc.initialized = vmaCreateBuffer(gpualloc.vkdevice->allocator, &bufCreateInfo, &allocCreateInfo, &gpualloc.buffer, &gpualloc.memory, &gpualloc.description);
		} else {
			if (gpualloc.type != XY2D_GPUALLOC_TYPE::SWAPCHAIN) {
				VkImageUsageFlags storage = (gpualloc.type == XY2D_GPUALLOC_TYPE::STORAGE)? VK_IMAGE_USAGE_STORAGE_BIT : 0;
				VkImageCreateInfo imageCreateInfo = { .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .extent.depth = 1U, .mipLevels = 1U, .arrayLayers = 1U, .imageType = VK_IMAGE_TYPE_2D, .tiling = VK_IMAGE_TILING_OPTIMAL, .samples = VK_SAMPLE_COUNT_1_BIT, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | storage };
				imageCreateInfo.extent.width = gpualloc.length.width;
				imageCreateInfo.extent.height = gpualloc.length.height;
				imageCreateInfo.initialLayout = static_cast<VkImageLayout>(gpualloc.layout);
				imageCreateInfo.format = gpualloc.rgbaFormat;
				VmaAllocationCreateInfo imageMemoryCreateInfo = { .priority = 1.0f, .usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST, .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT };
				VkResult result = vmaCreateImage(gpualloc.vkdevice->allocator, &imageCreateInfo, &imageMemoryCreateInfo, &gpualloc.image, &gpualloc.memory, VK_NULL_HANDLE);
				if (result != VK_SUCCESS) return result;
			}
			
			VkSamplerMipmapMode samplerFilter = (gpualloc.lerpFilter)? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
			VkFilter filter = (gpualloc.lerpFilter)? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
			VkSamplerCreateInfo imageSamplerInfo = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = filter, .minFilter = filter, .anisotropyEnable = VK_FALSE, .compareOp = VK_COMPARE_OP_ALWAYS, .compareEnable = VK_TRUE, .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK, .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, .unnormalizedCoordinates = VK_FALSE, .mipmapMode = samplerFilter, .minLod = 0.0f, .maxLod = VK_LOD_CLAMP_NONE };
			imageSamplerInfo.addressModeU = imageSamplerInfo.addressModeV = imageSamplerInfo.addressModeW = gpualloc.addressMode;
			VkResult result = vkCreateSampler(gpualloc.vkdevice->logical, &imageSamplerInfo, VK_NULL_HANDLE, &gpualloc.sampler);
			if (result != VK_SUCCESS) return result;
			
			VkImageViewCreateInfo imageViewCreateInfo = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .viewType = VK_IMAGE_VIEW_TYPE_2D, .components = { VK_COMPONENT_SWIZZLE_IDENTITY }, .subresourceRange = { .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1, .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT } };
			imageViewCreateInfo.image = gpualloc.image;
			imageViewCreateInfo.format = gpualloc.rgbaFormat;
			return gpualloc.initialized = vkCreateImageView(gpualloc.vkdevice->logical, &imageViewCreateInfo, VK_NULL_HANDLE, &gpualloc.view);
		}
	}
	
	xy2d_gpualloc xy2d_gpualloc_create(xy2d_device& vkdevice, XY2D_GPUALLOC_TYPE allocType, VkExtent2D length, VkBool32 lerpFilter = false, VkFormat rgbaFormat = VK_FORMAT_R16G16B16A16_UNORM, VkSamplerAddressMode addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, VkImage imageSource = VK_NULL_HANDLE) {
		xy2d_gpualloc allocation = { .vkdevice = &vkdevice, .type = allocType, .length = length, .rgbaFormat = rgbaFormat, .addressMode = addressMode, .lerpFilter = lerpFilter, .image = imageSource };
		xy2d_gpualloc_allocate(allocation);
		return allocation;
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	enum class XY2D_SHADER_STAGE {
		INVALID = 0x00000000,
		VERTEX = VK_SHADER_STAGE_VERTEX_BIT,
		FRAGMENT = VK_SHADER_STAGE_FRAGMENT_BIT,
		COMPUTE = VK_SHADER_STAGE_COMPUTE_BIT,
	};
	
	enum class XY2D_SHADER_UNIFORM {
		UBO     = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		SSBO    = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
		IMAGE2D = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
		SAMPLER = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
	};
	
	struct xy2d_shader {
		XY2D_SHADER_STAGE shaderStage = XY2D_SHADER_STAGE::INVALID;
		std::vector<XY2D_SHADER_UNIFORM> uniforms;
		std::vector<glm::uint32_t> spirvCode;
		std::string filePath;
	};
	
	xy2d_shader xy2d_shader_create(std::string filePath, XY2D_SHADER_STAGE shaderStage, std::vector<XY2D_SHADER_UNIFORM> uniforms = {}) {
		std::ifstream file(filePath, std::ios::ate | std::ios::binary);
		xy2d_shader shader = { .shaderStage = (file.is_open())? shaderStage : XY2D_SHADER_STAGE::INVALID, .uniforms = uniforms, .filePath = filePath };
		shader.spirvCode.resize(static_cast<size_t>(file.tellg()) / sizeof(glm::uint32_t));
		if (shader.shaderStage != XY2D_SHADER_STAGE::INVALID)
			file.seekg(0).read(reinterpret_cast<char*>(shader.spirvCode.data()), shader.spirvCode.size() * sizeof(glm::uint32_t));
		return shader;
	}
	
	struct xy2d_shaderpipe {
		xy2d_device* vkdevice = VK_NULL_HANDLE;
		xy2d_gpualloc stagingBuffer = {}, vertexBuffer = {}, uniformBuffer = {};
		VkDescriptorSetLayout descriptorLayout = VK_NULL_HANDLE;
		VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
		std::vector<xy2d_shader> shaderSources;
		std::vector<VkShaderEXT> shaderObjects;
		std::vector<XY2D_SHADER_STAGE> shaderStages;
		VkResult initialized = VK_ERROR_INITIALIZATION_FAILED;
	};
	
	void xy2d_shaderpipe_destroy(xy2d_shaderpipe& shaderpipe) {
		for(VkShaderEXT shaderObject : shaderpipe.shaderObjects) vkDestroyShaderEXTXY2D(shaderpipe.vkdevice->logical, shaderObject, VK_NULL_HANDLE);
		if (shaderpipe.descriptorLayout != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(shaderpipe.vkdevice->logical, shaderpipe.descriptorLayout, VK_NULL_HANDLE);
		if (shaderpipe.pipelineLayout != VK_NULL_HANDLE) vkDestroyPipelineLayout(shaderpipe.vkdevice->logical, shaderpipe.pipelineLayout, VK_NULL_HANDLE);
		if (shaderpipe.stagingBuffer.buffer != VK_NULL_HANDLE) xy2d_gpualloc_destroy(shaderpipe.stagingBuffer);
		if (shaderpipe.vertexBuffer.buffer != VK_NULL_HANDLE) xy2d_gpualloc_destroy(shaderpipe.vertexBuffer);
		if (shaderpipe.uniformBuffer.buffer != VK_NULL_HANDLE) xy2d_gpualloc_destroy(shaderpipe.uniformBuffer);
	}
	
	xy2d_shaderpipe xy2d_shaderpipe_create(xy2d_device& vkdevice, std::vector<xy2d_shader> shaderSources, uint32_t stageBufferSize = 0U, uint32_t vertexBufferSize = 0U, uint32_t uniformBufferSize = 0U) {
		xy2d_shaderpipe shaderpipe = { .vkdevice = &vkdevice, .shaderSources = shaderSources, .initialized = VK_SUCCESS };
		std::vector<VkDescriptorSetLayoutBinding> pbindings;
		for(glm::uint32_t bindings = 0, i = 0; i < static_cast<glm::uint32_t>(shaderpipe.shaderSources.size()); i++)
			for(glm::uint32_t j = 0; j < static_cast<glm::uint32_t>(shaderpipe.shaderSources[i].uniforms.size()); j++)
				pbindings.push_back({ bindings++, static_cast<VkDescriptorType>(shaderpipe.shaderSources[i].uniforms[j]), 1U, static_cast<VkShaderStageFlags>(shaderpipe.shaderSources[i].shaderStage) });
		
		VkDescriptorSetLayoutCreateInfo descriptorCreateInfo = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR };
		descriptorCreateInfo.bindingCount = static_cast<uint32_t>(pbindings.size());
		descriptorCreateInfo.pBindings = pbindings.data();
		vkCreateDescriptorSetLayout(shaderpipe.vkdevice->logical, &descriptorCreateInfo, VK_NULL_HANDLE, &shaderpipe.descriptorLayout);
		
		VkPipelineLayoutCreateInfo pipelineLayoutInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pPushConstantRanges = 0U };
		pipelineLayoutInfo.setLayoutCount = (shaderpipe.descriptorLayout != VK_NULL_HANDLE)? 1U : 0U;
		pipelineLayoutInfo.pSetLayouts = &shaderpipe.descriptorLayout;
		vkCreatePipelineLayout(shaderpipe.vkdevice->logical, &pipelineLayoutInfo, VK_NULL_HANDLE, &shaderpipe.pipelineLayout);
		
		std::vector<VkShaderCreateInfoEXT> sinfos;
		for(size_t i = 0; i < shaderpipe.shaderSources.size(); i++) {
			XY2D_SHADER_STAGE nextShaderStage = (i < shaderpipe.shaderSources.size() - 1)? shaderpipe.shaderSources[i + 1].shaderStage : XY2D_SHADER_STAGE::INVALID;
			VkShaderCreateInfoEXT shaderCreateInfo = { .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT, .flags = VK_SHADER_CREATE_LINK_STAGE_BIT_EXT, .codeType = VkShaderCodeTypeEXT::VK_SHADER_CODE_TYPE_SPIRV_EXT, .pName = "main", .setLayoutCount = 1 };
			shaderCreateInfo.stage = static_cast<VkShaderStageFlagBits>(shaderpipe.shaderSources[i].shaderStage);
			shaderCreateInfo.nextStage = static_cast<VkShaderStageFlags>(nextShaderStage);
			shaderCreateInfo.pCode = shaderpipe.shaderSources[i].spirvCode.data();
			shaderCreateInfo.codeSize = shaderpipe.shaderSources[i].spirvCode.size() * sizeof(glm::uint32_t);
			shaderCreateInfo.pSetLayouts = &shaderpipe.descriptorLayout;
			sinfos.push_back(shaderCreateInfo);
			shaderpipe.shaderStages.push_back(shaderpipe.shaderSources[i].shaderStage);
		}
		
		shaderpipe.shaderObjects.resize(shaderpipe.shaderSources.size());
		vkCreateShadersEXTXY2D(vkdevice.logical, static_cast<uint32_t>(sinfos.size()), sinfos.data(), VK_NULL_HANDLE, shaderpipe.shaderObjects.data());
		
		if (stageBufferSize > 0) shaderpipe.stagingBuffer = xy2d_gpualloc_create(vkdevice, XY2D_GPUALLOC_TYPE::STAGING, { stageBufferSize, 0U });
		if (vertexBufferSize > 0) shaderpipe.vertexBuffer = xy2d_gpualloc_create(vkdevice, XY2D_GPUALLOC_TYPE::VERTEX, { vertexBufferSize, 0U });
		if (uniformBufferSize > 0) shaderpipe.uniformBuffer = xy2d_gpualloc_create(vkdevice, XY2D_GPUALLOC_TYPE::UNIFORM, { uniformBufferSize, 0U });
		return shaderpipe;
	}
	
	xy2d_shaderpipe xy2d_shaderpipe_hotreload(xy2d_shaderpipe pipeline) {
		std::vector<xy2d_shader> sources;
		sources.reserve(pipeline.shaderSources.size());
		
		for(xy2d_shader shader : pipeline.shaderSources)
			sources.push_back(xy2d_shader_create(shader.filePath, shader.shaderStage, shader.uniforms));
		
		uint32_t stageBufferLength = pipeline.stagingBuffer.length.width;
		uint32_t vertexBufferLength = pipeline.vertexBuffer.length.width;
		uint32_t uniformBufferLength = pipeline.uniformBuffer.length.width;
		xy2d_shaderpipe hotreload_pipeline = xy2d_shaderpipe_create(*pipeline.vkdevice, sources, stageBufferLength, vertexBufferLength, uniformBufferLength);
		
		for(VkShaderEXT shaderObject : hotreload_pipeline.shaderObjects)
			if (shaderObject == VK_NULL_HANDLE) {
				xy2d_shaderpipe_destroy(hotreload_pipeline);
				return pipeline;
			}
		
		xy2d_shaderpipe_destroy(pipeline);
		return hotreload_pipeline;
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	enum class XY2D_ACCESSSTAGES : VkAccessFlags2 {
		TRANSFER = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
		COMPUTE = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
		RENDER = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		PRESENT = VK_ACCESS_2_NONE,
	};
	
	enum class XY2D_PIPELINESTAGES : VkPipelineStageFlags2 {
		TRANSFER = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
		COMPUTE  = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
		RENDER   = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		PRESENT  = VK_PIPELINE_STAGE_2_NONE,
	};
	
	struct xy2d_vertex {
		glm::vec2 xy, txcoord;
		glm::uint color;
	};
	
	struct xy2d_camera {
		glm::mat4 projection  = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
		glm::vec4 xrotation = { 0.0f, 0.0f, 0.0f, 0.0f };
		glm::vec4 yrotation = { 0.0f, 0.0f, 0.0f, 0.0f };
		glm::vec2 position = { 0.0f, 0.0f };
		glm::vec2 scale = { 0.0f, 0.0f };
		glm::vec2 origin = { 0.0f, 0.0f };
	};
	
	xy2d_camera xy2d_camera_orthographic(glm::vec2 dimensions, glm::vec2 position = glm::vec2(1.0, 1.0), glm::vec2 scale = glm::vec2(1.0, 1.0), glm::vec2 origin = glm::vec2(0.0, 0.0), glm::float32 theta = 0.0, glm::float32 znear = 1.0, glm::float32 zfar = -1.0) {
		glm::mat4 prj = glm::ortho(0.0f, dimensions.x, 0.0f, dimensions.y, znear, zfar);
		glm::vec4 xrot = glm::vec4(glm::cos(theta), -glm::sin(theta), 0.0, 0.0);
		glm::vec4 yrot = glm::vec4(glm::sin(theta), glm::cos(theta), 0.0, 0.0);
		return { .projection = prj, .xrotation = xrot, .yrotation = yrot, .position = position, .scale = scale, .origin = origin };
	}
	
	struct xy2d_renderstate {
		VkBool32 blending = VK_TRUE;
		VkBool32 clearOnLoad = VK_TRUE;
		VkClearValue clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
		VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
		VkPrimitiveTopology vertexTopology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	};
	
	struct xy2d_cmdbuffer {
		xy2d_device* vkdevice = VK_NULL_HANDLE;
		VkQueryPool timestampQueryPool = VK_NULL_HANDLE;
		VkCommandBuffer cmdbuffer = VK_NULL_HANDLE;
		uint32_t timestampQueryIndex = 0U;
		VkAccessFlags2 currentAccessFlags = VK_ACCESS_2_NONE;
		VkPipelineStageFlags2 currentStageFlags = VK_PIPELINE_STAGE_2_NONE;
	};
	
	void xy2d_cmdbuffer_barrier(xy2d_cmdbuffer& cmdbuffer, XY2D_PIPELINESTAGES destinationStage, XY2D_ACCESSSTAGES destinationAccessFlags, std::vector<xy2d_gpualloc*> imageTargets, XY2D_GPUALLOC_LAYOUT imageLayout = XY2D_GPUALLOC_LAYOUT::GENERAL) {
		std::vector<VkImageMemoryBarrier2> imageMemoryBarriers;
		
		for(xy2d_gpualloc* image : imageTargets) {
			VkImageMemoryBarrier2 imageBarrier = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
			imageBarrier.srcAccessMask = static_cast<VkAccessFlags2>(cmdbuffer.currentAccessFlags);
			imageBarrier.dstAccessMask = static_cast<VkAccessFlags2>(destinationAccessFlags);
			imageBarrier.srcStageMask = static_cast<VkPipelineStageFlags2>(cmdbuffer.currentStageFlags);
			imageBarrier.dstStageMask = static_cast<VkPipelineStageFlags2>(destinationStage);
			imageBarrier.subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1, };
			imageBarrier.image = image->image;
			imageBarrier.oldLayout = static_cast<VkImageLayout>(image->layout);
			imageBarrier.newLayout = static_cast<VkImageLayout>(imageLayout);
			
			if (image->layout == XY2D_GPUALLOC_LAYOUT::PRESENT_SRCKHR) {
				imageBarrier.srcAccessMask = VK_ACCESS_2_NONE;
				imageBarrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
			}
			image->layout = imageLayout;
			imageMemoryBarriers.push_back(imageBarrier);
		}
		
		VkMemoryBarrier2 memoryBarrier = { .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 };
		memoryBarrier.srcStageMask = static_cast<VkPipelineStageFlags2>(cmdbuffer.currentStageFlags);
		memoryBarrier.dstStageMask = static_cast<VkPipelineStageFlags2>(destinationStage);
		memoryBarrier.srcAccessMask = static_cast<VkAccessFlags2>(cmdbuffer.currentAccessFlags);
		memoryBarrier.dstAccessMask = static_cast<VkAccessFlags2>(destinationAccessFlags);
		
		VkDependencyInfo dependencyInfo = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
		dependencyInfo.memoryBarrierCount = 1U;
		dependencyInfo.pMemoryBarriers = &memoryBarrier;
		dependencyInfo.imageMemoryBarrierCount = imageMemoryBarriers.size();
		dependencyInfo.pImageMemoryBarriers = imageMemoryBarriers.data();
		vkCmdPipelineBarrier2(cmdbuffer.cmdbuffer, &dependencyInfo);
		
		cmdbuffer.currentAccessFlags = static_cast<VkAccessFlags2>(destinationAccessFlags);
		cmdbuffer.currentStageFlags = static_cast<VkPipelineStageFlags2>(destinationStage);
	}
	
	std::vector<glm::float64_t> xy2d_cmdbuffer_timestamps_query(xy2d_cmdbuffer& cmdbuffer) {
		std::vector<glm::float64_t> frametimes;
		#if XY2D_VALIDATION
			std::vector<VkDeviceSize> timestamps(cmdbuffer.timestampQueryIndex);
			vkGetQueryPoolResults(cmdbuffer.vkdevice->logical, cmdbuffer.timestampQueryPool, 0, timestamps.size(), timestamps.size() * sizeof(VkDeviceSize), timestamps.data(), sizeof(VkDeviceSize), VK_QUERY_RESULT_64_BIT);
			for(int i = 0; i < cmdbuffer.timestampQueryIndex; i ++) frametimes.push_back(double(timestamps[i]) * (double(cmdbuffer.vkdevice->properties.properties.limits.timestampPeriod) / 1000000.0));
		#endif
		return frametimes;
	}
	
	void xy2d_cmdbuffer_timestamps_inject(xy2d_cmdbuffer& cmdbuffer) {
		#if XY2D_VALIDATION
			vkCmdWriteTimestamp(cmdbuffer.cmdbuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, cmdbuffer.timestampQueryPool, cmdbuffer.timestampQueryIndex ++);
		#endif
	}
	
	void xy2d_shader_bind_uniforms(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline, std::vector<xy2d_gpualloc*> uniforms) {
		for(VkDeviceSize binding = 0; binding < uniforms.size(); binding++) {
			VkDescriptorBufferInfo bufferDescriptor = { .buffer = uniforms[binding]->buffer, .offset = 0U, .range = VK_WHOLE_SIZE };
			VkDescriptorImageInfo imageDescriptor = { .sampler = uniforms[binding]->sampler, .imageView = uniforms[binding]->view, .imageLayout = static_cast<VkImageLayout>(uniforms[binding]->layout) };
			VkDescriptorType descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			if (uniforms[binding]->type == XY2D_GPUALLOC_TYPE::ATTACHMENT) descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			if (uniforms[binding]->type == XY2D_GPUALLOC_TYPE::STORAGE) descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			
			VkWriteDescriptorSet writeDescriptorSet = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .pBufferInfo = &bufferDescriptor, .pImageInfo = &imageDescriptor, .dstBinding = static_cast<uint32_t>(binding), .descriptorType = descriptorType, .descriptorCount = 1U };
			VkPipelineBindPoint bindPoint = (pipeline.shaderStages[0] == XY2D_SHADER_STAGE::COMPUTE)? VK_PIPELINE_BIND_POINT_COMPUTE : VK_PIPELINE_BIND_POINT_GRAPHICS;
			vkCmdPushDescriptorSet(cmdbuffer.cmdbuffer, bindPoint, pipeline.pipelineLayout, 0U, 1U, &writeDescriptorSet);
		}
	}
	
	void xy2d_render_begin(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline, std::vector<xy2d_gpualloc*> imageTargets, glm::ivec4 xywh = { 0U, 0U, 0U, 0U }, xy2d_renderstate renderState = xy2d_renderstate()) {
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::RENDER, XY2D_ACCESSSTAGES::RENDER, imageTargets, XY2D_GPUALLOC_LAYOUT::GENERAL);
		
		if (xywh[0] == 0U && xywh[1] == 0U && xywh[2] == 0U && xywh[3] == 0U)
			xywh = { 0U, 0U, imageTargets[0]->length.width, imageTargets[0]->length.height };
		
		VkRect2D renderArea = { .offset = { xywh[0], xywh[1] }, .extent = { static_cast<uint32_t>(xywh[2]), static_cast<uint32_t>(xywh[3]) } };
		VkViewport dynamicViewPort = { .minDepth = 0.0f, .maxDepth = 1.0f, .width = static_cast<float>(xywh[2]), .height = static_cast<float>(xywh[3]), };
		std::vector<VkBool32> colorWrites, colorBlending;
		std::vector<VkColorBlendEquationEXT> colorBlendEqs;
		std::vector<VkRenderingAttachmentInfoKHR> colorAttachmentInfos;
		std::vector<VkColorComponentFlags> rgbaWriteMasks;
		
		for(xy2d_gpualloc* image : imageTargets) {
			colorAttachmentInfos.push_back({ .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR, .imageView = image->view, .imageLayout = (VkImageLayout) image->layout, .clearValue = renderState.clearColor, .loadOp = ((renderState.clearOnLoad)?VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE), .storeOp = VK_ATTACHMENT_STORE_OP_STORE });
			colorBlendEqs.push_back({ .colorBlendOp = VK_BLEND_OP_ADD, .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA, .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, .alphaBlendOp = VK_BLEND_OP_ADD, .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE, .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA });
			colorBlending.push_back(renderState.blending);
			rgbaWriteMasks.push_back(image->rgbaWriteMask);
			colorWrites.push_back(VK_TRUE);
		}
		
		VkRenderingInfoKHR dynamicRenderInfo = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR, .pColorAttachments = colorAttachmentInfos.data(), .colorAttachmentCount = static_cast<uint32_t>(colorAttachmentInfos.size()), .renderArea = renderArea, .layerCount = 1, };
		vkCmdBeginRendering(cmdbuffer.cmdbuffer, &dynamicRenderInfo);
		vkCmdBindShadersEXTXY2D(cmdbuffer.cmdbuffer, pipeline.shaderStages.size(), reinterpret_cast<VkShaderStageFlagBits*>(pipeline.shaderStages.data()), pipeline.shaderObjects.data());
		vkCmdSetViewportWithCount(cmdbuffer.cmdbuffer, 1U, &dynamicViewPort);
		vkCmdSetScissorWithCount(cmdbuffer.cmdbuffer, 1U, &renderArea);
		vkCmdSetColorWriteEnableEXTXY2D(cmdbuffer.cmdbuffer, colorWrites.size(), colorWrites.data());
		vkCmdSetColorBlendEnableEXTXY2D(cmdbuffer.cmdbuffer, 0, colorBlending.size(), colorBlending.data());
		vkCmdSetColorBlendEquationEXTXY2D(cmdbuffer.cmdbuffer, 0, colorBlendEqs.size(), colorBlendEqs.data());
		vkCmdSetColorWriteMaskEXTXY2D(cmdbuffer.cmdbuffer, 0, rgbaWriteMasks.size(), rgbaWriteMasks.data());
		vkCmdSetRasterizerDiscardEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetDepthWriteEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetDepthTestEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetDepthClampEnableEXTXY2D(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetDepthBiasEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetStencilTestEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetAlphaToCoverageEnableEXTXY2D(cmdbuffer.cmdbuffer, VK_FALSE);
		vkCmdSetPrimitiveRestartEnable(cmdbuffer.cmdbuffer, VK_FALSE);
		
		VkVertexInputBindingDescription2EXT vertexBindingDescr = { .sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, .binding = 0, .stride = sizeof(xy2d_vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX, .divisor = 1, .pNext = VK_NULL_HANDLE };
		const std::vector<VkVertexInputAttributeDescription2EXT> vertexAttributeDescr = {
			{ .sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, .pNext = VK_NULL_HANDLE, .binding = 0, .location = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(xy2d_vertex, xy) },
			{ .sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, .pNext = VK_NULL_HANDLE, .binding = 0, .location = 1, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(xy2d_vertex, txcoord) },
			{ .sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, .pNext = VK_NULL_HANDLE, .binding = 0, .location = 2, .format = VK_FORMAT_R32_UINT, .offset = offsetof(xy2d_vertex, color) },
		};
		vkCmdSetVertexInputEXTXY2D(cmdbuffer.cmdbuffer, 1U, &vertexBindingDescr, vertexAttributeDescr.size(), vertexAttributeDescr.data());
		vkCmdSetPolygonModeEXTXY2D(cmdbuffer.cmdbuffer, renderState.polygonMode);
		vkCmdSetPrimitiveTopology(cmdbuffer.cmdbuffer, renderState.vertexTopology);
		
		VkSampleMask sampleMask = VK_SAMPLE_COUNT_1_BIT;
		vkCmdSetRasterizationSamplesEXTXY2D(cmdbuffer.cmdbuffer, VK_SAMPLE_COUNT_1_BIT);
		vkCmdSetSampleMaskEXTXY2D(cmdbuffer.cmdbuffer, VK_SAMPLE_COUNT_1_BIT, &sampleMask);
		vkCmdSetCullMode(cmdbuffer.cmdbuffer, VK_CULL_MODE_NONE);
		vkCmdSetFrontFace(cmdbuffer.cmdbuffer, VK_FRONT_FACE_CLOCKWISE);
	}
	
	void xy2d_render_end(xy2d_cmdbuffer& cmdbuffer) {
		vkCmdEndRendering(cmdbuffer.cmdbuffer);
	}
	
	void xy2d_render_bind_vertex_buffer(xy2d_cmdbuffer& cmdbuffer, xy2d_gpualloc& vertexBuffer, uint32_t firstBinding = 0U) {
		vkCmdBindVertexBuffers(cmdbuffer.cmdbuffer, firstBinding, 1, &vertexBuffer.buffer, (VkDeviceSize[]){ 0 });
	}
	
	void xy2d_render_draw_vertex_buffer(xy2d_cmdbuffer& cmdbuffer, uint32_t vertexCount, uint32_t firstVertex, uint32_t instanceCount) {
		vkCmdDraw(cmdbuffer.cmdbuffer, vertexCount, instanceCount, firstVertex, 0);
	}
	
	void xy2d_compute_begin(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline) {
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::COMPUTE, XY2D_ACCESSSTAGES::COMPUTE, {});
		vkCmdBindShadersEXTXY2D(cmdbuffer.cmdbuffer, pipeline.shaderStages.size(), reinterpret_cast<VkShaderStageFlagBits*>(pipeline.shaderStages.data()), pipeline.shaderObjects.data());
	}
	
	void xy2d_compute_end(xy2d_cmdbuffer& cmdbuffer, glm::ivec3 groupSize) {
		vkCmdDispatch(cmdbuffer.cmdbuffer, groupSize.x, groupSize.y, groupSize.z);
	}
	
	void xy2d_transfer_buffer(xy2d_cmdbuffer& cmdbuffer, xy2d_gpualloc& stagingBuffer, size_t& offsetOfData, xy2d_gpualloc& buffer, void* dataPointer, size_t sizeOfData, uint32_t dstOffset = 0U) {
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::TRANSFER, XY2D_ACCESSSTAGES::TRANSFER, {});
		void* stagedOffset = static_cast<int8_t*>(stagingBuffer.description.pMappedData) + offsetOfData;
		SDL_memcpy(stagedOffset, dataPointer, sizeOfData);
		VkBufferCopy copyRegion { .srcOffset = offsetOfData, .dstOffset = dstOffset, .size = sizeOfData };
		vkCmdCopyBuffer(cmdbuffer.cmdbuffer, stagingBuffer.buffer, buffer.buffer, 1, &copyRegion);
		offsetOfData += sizeOfData;
	}
	
	void xy2d_transfer_image(xy2d_cmdbuffer& cmdbuffer, xy2d_gpualloc& stagingBuffer, size_t& offsetOfData, xy2d_gpualloc& image, void* dataPointer, uint32_t sizeOfData, uint32_t xpos, uint32_t ypos, uint32_t width, uint32_t height) {
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::TRANSFER, XY2D_ACCESSSTAGES::TRANSFER, { &image });
		void* stagedOffset = static_cast<int8_t*>(stagingBuffer.description.pMappedData) + offsetOfData;
		SDL_memcpy(stagedOffset, dataPointer, sizeOfData);
		
		VkBufferImageCopy copyRegion = {};
		copyRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		copyRegion.imageSubresource.layerCount = 1;
		copyRegion.imageOffset = { .x = static_cast<int32_t>(xpos), .y = static_cast<int32_t>(ypos), .z = 0 };
		copyRegion.imageExtent = { .width = width, .height = height, .depth = 1U };
		copyRegion.bufferOffset = static_cast<VkDeviceSize>(offsetOfData);
		vkCmdCopyBufferToImage(cmdbuffer.cmdbuffer, stagingBuffer.buffer, image.image, (VkImageLayout) image.layout, 1U, &copyRegion);
		offsetOfData += sizeOfData;
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	struct xy2d_renderer {
		xy2d_device* vkdevice = VK_NULL_HANDLE;
		xy2d_invoker<xy2d_cmdbuffer&, xy2d_gpualloc&> renderEvent = {};
		xy2d_invoker<VkExtent2D> resizeEvent = {};
		xy2d_invoker<> hotReloadEvent = {};
		
		std::vector<VkCommandBuffer> commandBuffers = std::vector<VkCommandBuffer>(XY2D_CMDBUFFER_COUNT);
		std::vector<glm::float64_t> frameTimeStamps;
		VkCommandPool commandPool = VK_NULL_HANDLE;
		VkQueryPool timestampQueryPool = VK_FALSE;
		std::vector<xy2d_gpualloc> swapChainImages = std::vector<xy2d_gpualloc>(XY2D_BUFFERED_IMAGES);
		VkSwapchainKHR swapChain = VK_NULL_HANDLE;
		uint32_t swapChainAcquiredIndex = 0U;
		std::vector<VkSemaphore> swapChainPresented = std::vector<VkSemaphore>(XY2D_BUFFERED_IMAGES);
		VkFence swapChainAcquired = VK_NULL_HANDLE;
		VkFence swapChainFinished = VK_NULL_HANDLE;
		
		VkSurfaceFormatKHR presentFormat = { VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
		VkSurfaceCapabilitiesKHR capabilities = {};
		VkResult initialized = VK_ERROR_INITIALIZATION_FAILED;
		VkResult forceHotReload = VK_ERROR_INITIALIZATION_FAILED;
	};
	
	void xy2d_renderer_destroy(xy2d_renderer& renderer) {
		std::for_each(renderer.swapChainImages.begin(), renderer.swapChainImages.end(), [&](xy2d_gpualloc swapImage) { xy2d_gpualloc_destroy(swapImage); });
		std::for_each(renderer.swapChainPresented.begin(), renderer.swapChainPresented.end(), [&](VkSemaphore semaphore) { vkDestroySemaphore(renderer.vkdevice->logical, semaphore, VK_NULL_HANDLE); });
		if (renderer.swapChainAcquired != VK_NULL_HANDLE) vkDestroyFence(renderer.vkdevice->logical, renderer.swapChainAcquired, VK_NULL_HANDLE);
		if (renderer.swapChainFinished != VK_NULL_HANDLE) vkDestroyFence(renderer.vkdevice->logical, renderer.swapChainFinished, VK_NULL_HANDLE);
		if (renderer.timestampQueryPool != VK_NULL_HANDLE) vkDestroyQueryPool(renderer.vkdevice->logical, renderer.timestampQueryPool, VK_NULL_HANDLE);
		if (renderer.commandPool != VK_NULL_HANDLE) vkDestroyCommandPool(renderer.vkdevice->logical, renderer.commandPool, VK_NULL_HANDLE);
		if (renderer.swapChain != VK_NULL_HANDLE) vkDestroySwapchainKHR(renderer.vkdevice->logical, renderer.swapChain, VK_NULL_HANDLE);
	}
	
	VkResult xy2d_renderer_swapchain(xy2d_renderer& renderer) {
		vkDeviceWaitIdle(renderer.vkdevice->logical);
		
		std::vector<VkSurfaceFormatKHR> surfaceFormats;
		xy2d_enumerate(surfaceFormats, vkGetPhysicalDeviceSurfaceFormatsKHR, renderer.vkdevice->physical, renderer.vkdevice->surface);
		auto findFormat = std::find_if(surfaceFormats.begin(), surfaceFormats.end(), [&](const VkSurfaceFormatKHR& format) { return renderer.presentFormat.colorSpace == format.colorSpace && renderer.presentFormat.format == format.format; });
		if (findFormat == surfaceFormats.end()) findFormat = std::find_if(surfaceFormats.begin(), surfaceFormats.end(), [&](const VkSurfaceFormatKHR& format) { return renderer.presentFormat.colorSpace == format.colorSpace; });
		renderer.presentFormat = *findFormat;
		
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(renderer.vkdevice->physical, renderer.vkdevice->surface, &renderer.capabilities);
		uint32_t width = std::clamp(xy2d_window_get_width(), renderer.capabilities.minImageExtent.width, renderer.capabilities.maxImageExtent.width);
		uint32_t height = std::clamp(xy2d_window_get_height(), renderer.capabilities.minImageExtent.height, renderer.capabilities.maxImageExtent.height);
		if (width <= 0 || height <= 0) return VK_ERROR_OUT_OF_DATE_KHR;
		
		VkSwapchainCreateInfoKHR swapChainCreateInfo = { .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, .imageArrayLayers = 1, .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE, .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, .presentMode =  VK_PRESENT_MODE_FIFO_KHR, .clipped = VK_TRUE };
		swapChainCreateInfo.surface = renderer.vkdevice->surface;
		swapChainCreateInfo.minImageCount = XY2D_BUFFERED_IMAGES;
		swapChainCreateInfo.imageExtent = { width, height };
		swapChainCreateInfo.imageFormat = renderer.presentFormat.format;
		swapChainCreateInfo.preTransform = renderer.capabilities.currentTransform;
		swapChainCreateInfo.imageColorSpace = renderer.presentFormat.colorSpace;
		swapChainCreateInfo.oldSwapchain = renderer.swapChain;
		VkResult result = vkCreateSwapchainKHR(renderer.vkdevice->logical, &swapChainCreateInfo, VK_NULL_HANDLE, &renderer.swapChain);
		if (result != VK_SUCCESS) return result;
		
		std::for_each(renderer.swapChainImages.begin(), renderer.swapChainImages.end(), [](xy2d_gpualloc& swapImage){ xy2d_gpualloc_destroy(swapImage); });
		vkDestroySwapchainKHR(renderer.vkdevice->logical, swapChainCreateInfo.oldSwapchain, VK_NULL_HANDLE);
		
		std::vector<VkImage> newSwapImages = std::vector<VkImage>(XY2D_BUFFERED_IMAGES);
		xy2d_enumerate(newSwapImages, vkGetSwapchainImagesKHR, renderer.vkdevice->logical, renderer.swapChain);
		for(uint32_t i = 0; i < renderer.swapChainImages.size(); i++)
			renderer.swapChainImages[i] = xy2d_gpualloc_create(*renderer.vkdevice, XY2D_GPUALLOC_TYPE::SWAPCHAIN, { width, height }, VK_FALSE, renderer.presentFormat.format, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, newSwapImages[i]);
		
		xy2d_invoker_invoke<VkExtent2D>(renderer.resizeEvent, { width, height });
		
		if (renderer.swapChainAcquired != VK_NULL_HANDLE) vkDestroyFence(renderer.vkdevice->logical, renderer.swapChainAcquired, VK_NULL_HANDLE);
		VkFenceCreateInfo unsignaledFenceCreateInfo = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = static_cast<VkFenceCreateFlags>(VK_FALSE) };
		vkCreateFence(renderer.vkdevice->logical, &unsignaledFenceCreateInfo, VK_NULL_HANDLE, &renderer.swapChainAcquired);
		
		if (renderer.swapChainFinished != VK_NULL_HANDLE) vkDestroyFence(renderer.vkdevice->logical, renderer.swapChainFinished, VK_NULL_HANDLE);
		VkFenceCreateInfo signaledFenceCreateInfo = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = static_cast<VkFenceCreateFlags>(VK_TRUE) };
		vkCreateFence(renderer.vkdevice->logical, &signaledFenceCreateInfo, VK_NULL_HANDLE, &renderer.swapChainFinished);
		return result;
	}
	
	VkResult xy2d_renderer_frame_present(xy2d_renderer& renderer) {
		VkResult result = vkAcquireNextImageKHR(renderer.vkdevice->logical, renderer.swapChain, UINT64_MAX, VK_NULL_HANDLE, renderer.swapChainAcquired, &renderer.swapChainAcquiredIndex);
		if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) return xy2d_renderer_swapchain(renderer);
		
		vkWaitForFences(renderer.vkdevice->logical, 1U, &renderer.swapChainAcquired, VK_TRUE, UINT64_MAX);
		vkResetFences(renderer.vkdevice->logical, 1U, &renderer.swapChainAcquired);
			vkResetCommandBuffer(renderer.commandBuffers[renderer.swapChainAcquiredIndex], 0U);
			VkCommandBufferBeginInfo commandBufferBeginInfo = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT };
			vkBeginCommandBuffer(renderer.commandBuffers[renderer.swapChainAcquiredIndex], &commandBufferBeginInfo);
				
				xy2d_cmdbuffer cmdbuffer = { .vkdevice = renderer.vkdevice, .cmdbuffer = renderer.commandBuffers[renderer.swapChainAcquiredIndex], .timestampQueryPool = renderer.timestampQueryPool };
				xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
				xy2d_invoker_invoke<xy2d_cmdbuffer&, xy2d_gpualloc&>(renderer.renderEvent, cmdbuffer, renderer.swapChainImages[renderer.swapChainAcquiredIndex]);
				xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::PRESENT, XY2D_ACCESSSTAGES::PRESENT, { &renderer.swapChainImages[renderer.swapChainAcquiredIndex] }, XY2D_GPUALLOC_LAYOUT::PRESENT_SRCKHR);
				xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
				
			vkEndCommandBuffer(renderer.commandBuffers[renderer.swapChainAcquiredIndex]);
		vkWaitForFences(renderer.vkdevice->logical, 1U, &renderer.swapChainFinished, VK_TRUE, UINT64_MAX);
		vkResetFences(renderer.vkdevice->logical, 1U, &renderer.swapChainFinished);
		
		renderer.frameTimeStamps = xy2d_cmdbuffer_timestamps_query(cmdbuffer);
		vkResetQueryPool(renderer.vkdevice->logical, renderer.timestampQueryPool, 0, XY2D_TIMESTAMPS_COUNT);
		
		if (renderer.forceHotReload == VK_SUCCESS) {
			xy2d_invoker_invoke<>(renderer.hotReloadEvent);
			renderer.forceHotReload = VK_SUBOPTIMAL_KHR;
			return xy2d_renderer_swapchain(renderer);
		}
		
		VkCommandBufferSubmitInfo cmdBufferSubmitInfo = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = renderer.commandBuffers[renderer.swapChainAcquiredIndex] };
		VkSemaphoreSubmitInfo signalSemaphoreInfo = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO, .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .semaphore = renderer.swapChainPresented[renderer.swapChainAcquiredIndex] };
		VkSubmitInfo2 queueSubmitInfo = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2, .commandBufferInfoCount = 1U, .signalSemaphoreInfoCount = 1U, .waitSemaphoreInfoCount = 0U, .pCommandBufferInfos = &cmdBufferSubmitInfo, .pSignalSemaphoreInfos = &signalSemaphoreInfo };
		VkPresentInfoKHR presentInfo = { .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, .swapchainCount = 1U, .waitSemaphoreCount = 1U, .pImageIndices = &renderer.swapChainAcquiredIndex, .pSwapchains = &renderer.swapChain, .pWaitSemaphores = &renderer.swapChainPresented[renderer.swapChainAcquiredIndex] };
		vkQueueSubmit2(renderer.vkdevice->renderQueue, 1U, &queueSubmitInfo, renderer.swapChainFinished);
		return vkQueuePresentKHR(renderer.vkdevice->renderQueue, &presentInfo);
	}
	
	xy2d_renderer xy2d_renderer_create(xy2d_device& vkdevice) {
		xy2d_renderer renderer = { .vkdevice = &vkdevice };
		VkSemaphoreCreateInfo semaphoreCreateInfo = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		for(uint32_t i = 0U; i < XY2D_BUFFERED_IMAGES; i++)
			vkCreateSemaphore(renderer.vkdevice->logical, &semaphoreCreateInfo, VK_NULL_HANDLE, &renderer.swapChainPresented[i]);
		
		VkCommandPoolCreateInfo commandPoolCreateInfo = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT };
		commandPoolCreateInfo.queueFamilyIndex = renderer.vkdevice->queueFamily;
		vkCreateCommandPool(renderer.vkdevice->logical, &commandPoolCreateInfo, VK_NULL_HANDLE, &renderer.commandPool);
		
		VkCommandBufferAllocateInfo commandBufferAllocateInfo = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = XY2D_CMDBUFFER_COUNT };
		commandBufferAllocateInfo.commandPool = renderer.commandPool;
		vkAllocateCommandBuffers(renderer.vkdevice->logical, &commandBufferAllocateInfo, renderer.commandBuffers.data());
		
		VkQueryPoolCreateInfo queryPoolCreateInfo = { .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_TIMESTAMP, .queryCount = XY2D_TIMESTAMPS_COUNT };
		vkCreateQueryPool(vkdevice.logical, &queryPoolCreateInfo, VK_NULL_HANDLE, &renderer.timestampQueryPool);
		vkResetQueryPool(vkdevice.logical, renderer.timestampQueryPool, 0, XY2D_TIMESTAMPS_COUNT);
		
		renderer.initialized = xy2d_renderer_swapchain(renderer);
		return renderer;
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	void xy2d_renderpass(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline, std::vector<xy2d_gpualloc*> imageTargets, std::vector<xy2d_gpualloc*> uniforms, std::vector<glm::ivec3> drawCalls, glm::ivec4 xywh = { 0U, 0U, 0U, 0U }, xy2d_renderstate renderState = xy2d_renderstate()) {
		std::vector<xy2d_gpualloc*> imageBarriers;
		for(xy2d_gpualloc* un : uniforms)
			if (un->type == XY2D_GPUALLOC_TYPE::ATTACHMENT || un->type == XY2D_GPUALLOC_TYPE::SWAPCHAIN || un->type == XY2D_GPUALLOC_TYPE::STORAGE)
				imageBarriers.push_back(un);
		
		xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::RENDER, XY2D_ACCESSSTAGES::RENDER, imageBarriers);
		xy2d_render_begin(cmdbuffer, pipeline, imageTargets, xywh, renderState);
		xy2d_shader_bind_uniforms(cmdbuffer, pipeline, uniforms);
		xy2d_render_bind_vertex_buffer(cmdbuffer, pipeline.vertexBuffer);
			for(glm::ivec3 draw : drawCalls)
				xy2d_render_draw_vertex_buffer(cmdbuffer, draw[0], draw[1], draw[2]);
		xy2d_render_end(cmdbuffer);
		xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
	}
	
	struct xy2d_transfer { xy2d_gpualloc* allocation; void* datapointer; size_t length; uint32_t xpos, ypos, width, height; };
	void xy2d_transferpass(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline, std::vector<xy2d_transfer> transferCalls) {
		size_t stagingOffset = 0;
		for(xy2d_transfer tr : transferCalls) {
			xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
			if (tr.allocation->type == XY2D_GPUALLOC_TYPE::ATTACHMENT || tr.allocation->type == XY2D_GPUALLOC_TYPE::SWAPCHAIN || tr.allocation->type == XY2D_GPUALLOC_TYPE::STORAGE) {
				xy2d_transfer_image(cmdbuffer, pipeline.stagingBuffer, stagingOffset, *tr.allocation, tr.datapointer, tr.length, tr.xpos, tr.ypos, tr.width, tr.height);
			} else {
				xy2d_transfer_buffer(cmdbuffer, pipeline.stagingBuffer, stagingOffset, *tr.allocation, tr.datapointer, tr.length);
			}
			xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
		}
	}
	
	void xy2d_computepass(xy2d_cmdbuffer& cmdbuffer, xy2d_shaderpipe& pipeline, std::vector<xy2d_gpualloc*> uniforms, std::vector<glm::ivec3> dispatches) {
		std::vector<xy2d_gpualloc*> imageBarriers;
		for(xy2d_gpualloc* un : uniforms)
			if (un->type == XY2D_GPUALLOC_TYPE::ATTACHMENT || un->type == XY2D_GPUALLOC_TYPE::SWAPCHAIN || un->type == XY2D_GPUALLOC_TYPE::STORAGE)
				imageBarriers.push_back(un);
		
		xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
		xy2d_cmdbuffer_barrier(cmdbuffer, XY2D_PIPELINESTAGES::COMPUTE, XY2D_ACCESSSTAGES::COMPUTE, imageBarriers);
		vkCmdBindShadersEXTXY2D(cmdbuffer.cmdbuffer, pipeline.shaderStages.size(), reinterpret_cast<VkShaderStageFlagBits*>(pipeline.shaderStages.data()), pipeline.shaderObjects.data());
		xy2d_shader_bind_uniforms(cmdbuffer, pipeline, uniforms);
			for(glm::ivec3 groupSize : dispatches)
				vkCmdDispatch(cmdbuffer.cmdbuffer, groupSize.x, groupSize.y, groupSize.z);
		xy2d_cmdbuffer_timestamps_inject(cmdbuffer);
	}
	
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	struct xy2d_sprite {
		xy2d_vertex vertices[6] = {
			{ glm::vec2(0.0, 0.0), glm::vec2(0.0, 0.0), glm::uint32(0xFFFFFFFFU) },
			{ glm::vec2(1.0, 0.0), glm::vec2(1.0, 0.0), glm::uint32(0xFFFFFFFFU) },
			{ glm::vec2(1.0, 1.0), glm::vec2(1.0, 1.0), glm::uint32(0xFFFFFFFFU) },
			{ glm::vec2(0.0, 0.0), glm::vec2(0.0, 0.0), glm::uint32(0xFFFFFFFFU) },
			{ glm::vec2(1.0, 1.0), glm::vec2(1.0, 1.0), glm::uint32(0xFFFFFFFFU) },
			{ glm::vec2(0.0, 1.0), glm::vec2(0.0, 1.0), glm::uint32(0xFFFFFFFFU) },
		};
		
		glm::int32_t batchIndex = -1.0;
		glm::vec4 xywh = glm::vec4(0.0, 0.0, 1.0, 1.0);
		glm::vec4 uv_xywh = glm::vec4(0.0, 0.0, 1.0, 1.0);
		glm::vec2 xyscale = glm::vec2(1.0, 1.0);
		glm::vec2 xyorigin = glm::vec2(0.0, 0.0);
		glm::float32 theta = 0.0;
		glm::float32 depth = 0.0;
		glm::uint32 color = 0xFFFFFFFFU;
	};
	
	xy2d_sprite& xy2d_sprite_position(xy2d_sprite& sprite, glm::vec2 xy) { sprite.xywh.x = xy.x; sprite.xywh.y = xy.y; return sprite; }
	xy2d_sprite& xy2d_sprite_size(xy2d_sprite& sprite, glm::vec2 wh) { sprite.xywh.z = wh.x; sprite.xywh.w = wh.y; return sprite; }
	xy2d_sprite& xy2d_sprite_origin(xy2d_sprite& sprite, glm::vec2 xyorigin) { sprite.xyorigin = xyorigin; return sprite; }
	xy2d_sprite& xy2d_sprite_scale(xy2d_sprite& sprite, glm::vec2 xyscale) { sprite.xyscale = xyscale; return sprite; }
	xy2d_sprite& xy2d_sprite_rotate(xy2d_sprite& sprite, glm::float32 theta) { sprite.theta = theta; return sprite; }
	xy2d_sprite& xy2d_sprite_texture(xy2d_sprite& sprite, glm::vec4 uv_xywh) { sprite.uv_xywh = uv_xywh; return sprite; }
	xy2d_sprite& xy2d_sprite_color(xy2d_sprite& sprite, glm::uint32 col) { sprite.color = col; return sprite; }
	xy2d_sprite& xy2d_sprite_depth(xy2d_sprite& sprite, glm::float32 dpt) { sprite.depth = dpt; return sprite; }
	size_t xy2d_sprite_sizeof() { return sizeof(xy2d_sprite::vertices); }
	glm::vec4 xy2d_sprite_uvcoords(glm::vec4 xywh, glm::vec2 textsize) { return glm::vec4(xywh.x, xywh.y, xywh.x + xywh.z, xywh.y + xywh.w) / glm::vec4(textsize.x, textsize.y, textsize.x, textsize.y); }
	
	xy2d_sprite& xy2d_sprite_update(xy2d_sprite& sprite) {
		sprite.vertices[0] = { glm::vec2(sprite.xywh.x, sprite.xywh.y), glm::vec2(sprite.uv_xywh.x, sprite.uv_xywh.y), sprite.color };
		sprite.vertices[1] = { glm::vec2(sprite.xywh.x + sprite.xywh.z, sprite.xywh.y), glm::vec2(sprite.uv_xywh.x + sprite.uv_xywh.z, sprite.uv_xywh.y), sprite.color };
		sprite.vertices[4] = { glm::vec2(sprite.xywh.x + sprite.xywh.z, sprite.xywh.y + sprite.xywh.w), glm::vec2(sprite.uv_xywh.x + sprite.uv_xywh.z, sprite.uv_xywh.y + sprite.uv_xywh.w), sprite.color };
		sprite.vertices[5] = { glm::vec2(sprite.xywh.x, sprite.xywh.y + sprite.xywh.w), glm::vec2(sprite.uv_xywh.x, sprite.uv_xywh.y + sprite.uv_xywh.w), sprite.color };
		
		glm::mat2 rotmatrix = glm::mat2(glm::cos(sprite.theta), -glm::sin(sprite.theta), glm::sin(sprite.theta), glm::cos(sprite.theta));
		for(size_t i = 0, corner[4] = { 0, 1, 4, 5 }; i < std::size(corner); i++) {
			glm::vec2 xypos = glm::vec2(sprite.vertices[corner[i]].xy);
			xypos -= glm::vec2(sprite.xywh);
			xypos = rotmatrix * ((xypos - sprite.xyorigin) * sprite.xyscale);
			xypos += glm::vec2(sprite.xywh);
			sprite.vertices[corner[i]].xy = xypos;
		}
		
		sprite.vertices[2] = sprite.vertices[4], sprite.vertices[3] = sprite.vertices[0];
		return sprite;
	}
	
	xy2d_sprite xy2d_sprite_create(glm::vec4 xywh, glm::vec4 uv_xywh = {0.0, 0.0, 1.0, 1.0}, glm::vec2 xyscale = {1.0, 1.0}, glm::vec2 xyorigin = {0.0, 0.0}, glm::float32 theta = 0.0f, glm::float32 depth = 0.0f, glm::uint32 color = 0xFFFFFFFFU) {
		xy2d_sprite newSprite = { .xywh = xywh, .uv_xywh = uv_xywh, .xyscale = xyscale, .xyorigin = xyorigin, .theta = theta, .depth = depth, .color = color };
		return xy2d_sprite_update(newSprite);
	}
#endif
