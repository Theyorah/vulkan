#include "program.hpp"	
#include <GLFW/glfw3.h>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <cstring>
#include <string>
#include <vulkan/vulkan_core.h>
#include <fstream>

struct	SwapChainSupportDetails {
	VkSurfaceCapabilitiesKHR		capabilities{};
	std::vector<VkSurfaceFormatKHR>	formats;
	std::vector<VkPresentModeKHR>	presentModes;
};

static SwapChainSupportDetails	querySwapChainSupport(VkPhysicalDevice const & device, VkSurfaceKHR const & surface) {
	SwapChainSupportDetails	swapCHainSupportDetails{};
	uint32_t				surfaceFormatCount = 0;
	uint32_t				presentModeCount = 0;

	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
		&swapCHainSupportDetails.capabilities) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical device surface capabilities");

	if (vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
		&surfaceFormatCount, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical device surface formats");
	swapCHainSupportDetails.formats.resize(surfaceFormatCount);
	if (vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
		&surfaceFormatCount, swapCHainSupportDetails.formats.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical device surface formats");

	if (vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
		&presentModeCount, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical device surface present modes");
	swapCHainSupportDetails.presentModes.resize(presentModeCount);
	if (vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
		&presentModeCount, swapCHainSupportDetails.presentModes.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical device surface present modes");

	return (swapCHainSupportDetails);
}

static VkSurfaceFormatKHR	chooseSwapChainSurfaceFormat(std::vector<VkSurfaceFormatKHR> const & availableFormats) {
	for (VkSurfaceFormatKHR const & surfaceFormat : availableFormats) {
		if (surfaceFormat.format == VK_FORMAT_B8G8R8A8_SRGB
			&& surfaceFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
			return (surfaceFormat);
	}
	return (availableFormats[0]);
}

static VkPresentModeKHR	chooseSwapChainPresentMode(std::vector<VkPresentModeKHR> const & availablePresentModes) {
	for (VkPresentModeKHR const & presentMode : availablePresentModes) {
		if (presentMode == VK_PRESENT_MODE_MAILBOX_KHR)
			return (presentMode);
	}

	return (VK_PRESENT_MODE_FIFO_KHR);
}

static VkExtent2D	chooseSwapChainExtent(VkSurfaceCapabilitiesKHR const & capabilities, GLFWwindow * window) {
	if (capabilities.currentExtent.width != UINT32_MAX)
		return (capabilities.currentExtent);

	VkExtent2D	extent;
	int			width;
	int			height;
	glfwGetFramebufferSize(window, &width, &height);
	extent.width = static_cast<uint32_t>(width);
	extent.height = static_cast<uint32_t>(height);

	if (extent.width > capabilities.maxImageExtent.width)
		extent.width = capabilities.maxImageExtent.width;
	else if (extent.width < capabilities.minImageExtent.width)
		extent.width = capabilities.minImageExtent.width;

	if (extent.height > capabilities.maxImageExtent.height)
		extent.height = capabilities.maxImageExtent.height;
	else if (extent.height < capabilities.minImageExtent.height)
		extent.height = capabilities.minImageExtent.height;

	return (extent);
}

static bool	checkDeviceExtensionSupport(VkPhysicalDevice const & device, char const * extension) {
	uint32_t	extensionCount;

	if (vkEnumerateDeviceExtensionProperties(device, nullptr,
		&extensionCount, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query extension properties");
	if (extensionCount == 0)
		return (false);
	std::vector<VkExtensionProperties> extensionProperties(extensionCount);
	if (vkEnumerateDeviceExtensionProperties(device, nullptr,
		&extensionCount, extensionProperties.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query extension properties");

	for (VkExtensionProperties const & extensionProperty : extensionProperties)
		if (strcmp(extension, extensionProperty.extensionName) == 0)
			return (true);

	return (false);
}

static bool	checkValidationLayerSupport(char const * validationLayerName) {
	uint32_t	layerCount;

	if (vkEnumerateInstanceLayerProperties(&layerCount, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query instance layer properties");
	if (layerCount == 0)
		return (false);
	std::vector<VkLayerProperties> availableLayers(layerCount);
	if (vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query instance layer properties");

	for (VkLayerProperties const & layerProperties : availableLayers)
		if (strcmp(validationLayerName, layerProperties.layerName) == 0)
			return (true);

	return (false);
}

static bool	isDeviceSuitable(VkPhysicalDevice const & device, VkSurfaceKHR const & surface, Program::QueueFamilyIndices const & indices) {
	if (!indices.isComplete()) {
		return (false);
	}

	if (!checkDeviceExtensionSupport(device, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
		return (false);
	}

	SwapChainSupportDetails	swapChainSupportDetails
		= querySwapChainSupport(device, surface);
	if (!(swapChainSupportDetails.capabilities.supportedUsageFlags
		& VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {
		return (false);
	}
	if (!(swapChainSupportDetails.capabilities.supportedCompositeAlpha
		& VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)) {
		return (false);
	}
	if (swapChainSupportDetails.formats.empty()
		|| swapChainSupportDetails.presentModes.empty()) {
		return (false);
	}

	VkFormatProperties	depthFormatProperties{};
	vkGetPhysicalDeviceFormatProperties(device, VK_FORMAT_D32_SFLOAT, &depthFormatProperties);
	if (!(depthFormatProperties.optimalTilingFeatures
		& VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) {
		return (false);
	}

	return (true);
}

static Program::QueueFamilyIndices	findQueueFamilies(VkPhysicalDevice const & physicalDevice, VkSurfaceKHR const & surface) {
	Program::QueueFamilyIndices	queueFamilyIndices{};
	uint32_t					queueFamilyCount = 0;

	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
	std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice,
		&queueFamilyCount, queueFamilies.data());

	for (size_t i = 0; i < queueFamilyCount; ++i) {
		VkBool32 presentSupport = VK_FALSE;
		if (vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport)
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to query surface support");

		if (presentSupport && !queueFamilyIndices.presentFound) {
			queueFamilyIndices.presentFamily = i;
			queueFamilyIndices.presentFound = true;
		}

		if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT
			&& !queueFamilyIndices.graphicsFound) {
			queueFamilyIndices.graphicsFamily = i;
			queueFamilyIndices.graphicsFound = true;
		}

		if (queueFamilyIndices.isComplete())
			break;
	}
	return (queueFamilyIndices);
}

static std::vector<uint32_t>	readSpirvFile(std::string const & filename) {
	std::ifstream			file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open())
		throw std::runtime_error("Failed to open shader file");

	std::streamsize const	fileSize = static_cast<std::streamsize>(file.tellg());

	if (fileSize <= 0 || fileSize % sizeof(uint32_t) != 0)
		throw std::runtime_error("Invalid SPIR-V file size");
	
	std::vector<uint32_t>	code(static_cast<size_t>(fileSize) / sizeof(uint32_t));

	file.seekg(0);

	if (!file.read(reinterpret_cast<char *>(code.data()), fileSize))
		throw std::runtime_error("Failed to read shader file");

	return (code);
}

Program::Program() {
	window = nullptr;
	instance = VK_NULL_HANDLE;
	surface = VK_NULL_HANDLE;
	physicalDevice = VK_NULL_HANDLE;
	device = VK_NULL_HANDLE;
	graphicsQueue = VK_NULL_HANDLE;
	presentQueue = VK_NULL_HANDLE;
	swapChain = VK_NULL_HANDLE;
	renderPass = VK_NULL_HANDLE;
	pipelineLayout = VK_NULL_HANDLE;
	graphicsPipeline = VK_NULL_HANDLE;
	commandPool = VK_NULL_HANDLE;
	vertexBuffer = VK_NULL_HANDLE;
	vertexBufferMemory = VK_NULL_HANDLE;
	indexBuffer = VK_NULL_HANDLE;
	indexBufferMemory = VK_NULL_HANDLE;
	currentFrame = 0;
	rotation = identityMatrix();
	translationX = 0.0f;
	translationY = 0.0f;
	translationZ = 0.0f;
}

Program::~Program() {
	if (device != VK_NULL_HANDLE) {
		vkDeviceWaitIdle(device);
	}
	for (VkSemaphore const & semaphore : imageAvailableSemaphores) {
		if (semaphore != VK_NULL_HANDLE)
			vkDestroySemaphore(device, semaphore, nullptr);
	}
	for (VkSemaphore const & semaphore : renderFinishedSemaphores) {
		if (semaphore != VK_NULL_HANDLE)
			vkDestroySemaphore(device, semaphore, nullptr);
	}
	for (VkFence const & fence : inFlightFences) {
		if (fence != VK_NULL_HANDLE)
			vkDestroyFence(device, fence, nullptr);
	}
	if (indexBuffer != VK_NULL_HANDLE) {
		vkDestroyBuffer(device, indexBuffer, nullptr);
	}
	if (indexBufferMemory != VK_NULL_HANDLE) {
		vkFreeMemory(device, indexBufferMemory, nullptr);
	}
	if (vertexBuffer != VK_NULL_HANDLE) {
		vkDestroyBuffer(device, vertexBuffer, nullptr);
	}
	if (vertexBufferMemory != VK_NULL_HANDLE) {
		vkFreeMemory(device, vertexBufferMemory, nullptr);
	}
	if (commandPool != VK_NULL_HANDLE) {
		vkDestroyCommandPool(device, commandPool, nullptr);
	}
	if (graphicsPipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(device, graphicsPipeline, nullptr);
	}
	if (pipelineLayout != VK_NULL_HANDLE) {
		vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
	}
	for (VkFramebuffer const & frameBuffer : frameBuffers) {
		if (frameBuffer != VK_NULL_HANDLE)
			vkDestroyFramebuffer(device, frameBuffer, nullptr);
	}
	for (VkImageView const & imageView : depthImageViews) {
		if (imageView != VK_NULL_HANDLE)
			vkDestroyImageView(device, imageView, nullptr);
	}
	for (VkImage const & image : depthImages) {
		if (image != VK_NULL_HANDLE)
		vkDestroyImage(device, image, nullptr);
	}
	for (VkDeviceMemory const & memory : depthImageMemories) {
		if (memory != VK_NULL_HANDLE)
			vkFreeMemory(device, memory, nullptr);
	}
	if (renderPass != VK_NULL_HANDLE) {
		vkDestroyRenderPass(device, renderPass, nullptr);
	}
	for (VkImageView const & imageView : swapChainImageViews) {
		if (imageView != VK_NULL_HANDLE)
			vkDestroyImageView(device, imageView, nullptr);
	}
	if (swapChain != VK_NULL_HANDLE) {
		vkDestroySwapchainKHR(device, swapChain, nullptr);
	}
	if (device != VK_NULL_HANDLE) {
		vkDestroyDevice(device, nullptr);
	}
	if (surface != VK_NULL_HANDLE) {
		vkDestroySurfaceKHR(instance, surface, nullptr);
	}
	if (instance != VK_NULL_HANDLE) {
		vkDestroyInstance(instance, nullptr);
	}
	if (window) {
		glfwDestroyWindow(window);
	}
	glfwTerminate();
}

void	Program::run(char const * path) {
	loadBMP("image.bmp");
	loadOBJ(path);
	initWindow();
	initVulkan();
	mainLoop();
}

void	Program::mainLoop() {
	double	currentTime;
	double	previousTime;
	float	deltaTime;
	bool	rotating;
	bool	rpress;
	bool	rpressed;
	float	speed;

	previousTime = glfwGetTime();
	rpressed = false;
	rotating = true;
	speed = 1.5f;
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		currentTime = glfwGetTime();
		deltaTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;
		rpress = (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
		if (rpress && !rpressed)
			rotating = !rotating;
		rpressed = rpress;
		if (rotating == true) {
			rotation = multiplyMatrix(rotationYMatrix(speed * deltaTime), rotation);
		} else {
			updateRotation(speed, deltaTime);
			updateTranslation(speed, deltaTime);
		}
		drawFrame();
	}
}

void	Program::initWindow() {
	if (!glfwInit())
		throw std::runtime_error("Failed to initialize GLFW");

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	window = glfwCreateWindow(WIDTH, HEIGHT, "FIRST", nullptr, nullptr);
	if (!window)
		throw std::runtime_error("Failed to create a window");
}

void	Program::initVulkan() {
	createInstance();
	createSurface();
	pickPhysicalDevice();
	createLogicalDevice();
	createCommandPool();
	createSwapChain();
	createImageViews();
	createRenderPass();
	createGraphicsPipeline();
	createDepthRessources();
	createFrameBuffers();
	createCommandBuffers();
	createVertexBuffer();
	createIndexBuffer();
	createSyncObjects();
}

void	Program::createInstance() {
	uint32_t				glfwExtensionCount;
	char const				**glfwExtensions;
	VkApplicationInfo		appInfo{};
	VkInstanceCreateInfo	createInfo{};
	char const				*validationLayerName;

	validationLayerName = "VK_LAYER_KHRONOS_validation";
	if (enableValidationLayers && !checkValidationLayerSupport(validationLayerName))
		throw std::runtime_error("Validation layer unsupported");

	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "Scop";
	appInfo.apiVersion = VK_API_VERSION_1_3;

	glfwExtensionCount = 0;
	glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
	if (glfwExtensionCount == 0 || glfwExtensions == nullptr)
		throw std::runtime_error("Failed to get GLFW Vulkan Extensions");

	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledExtensionCount = glfwExtensionCount;
	createInfo.ppEnabledExtensionNames = glfwExtensions;

	if (enableValidationLayers) {
		createInfo.enabledLayerCount = 1;
		createInfo.ppEnabledLayerNames = &validationLayerName;
	}
	else {
		createInfo.enabledLayerCount = 0;
		createInfo.ppEnabledLayerNames = nullptr;
	}

	if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS)
		throw std::runtime_error("Failed to create Vulkan instance");
}

void	Program::createSurface() {
	if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS)
		throw std::runtime_error("Failed to create window surface");
}

void	Program::pickPhysicalDevice() {
	uint32_t	deviceCount = 0;
	if (vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical devices");
	if (deviceCount == 0)
		throw std::runtime_error("No GPUs with vulkan support");
	std::vector<VkPhysicalDevice> devices(deviceCount);
	if (vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query physical devices");

	for (VkPhysicalDevice const & device : devices) {
		QueueFamilyIndices	indices = findQueueFamilies(device, surface);
		if (isDeviceSuitable(device, surface, indices)) {
			physicalDevice = device;
			queueFamilyIndices = indices;
			break;
		}
	}

	if (physicalDevice == VK_NULL_HANDLE)
		throw std::runtime_error("No GPU supports graphics commands");
}

void	Program::createLogicalDevice() {
	float									queuePriority = 1.0f;
	VkPhysicalDeviceFeatures				deviceFeatures{};
	VkDeviceCreateInfo						createInfo{};
	char const								*deviceExtensions[]
		= {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
	std::vector<VkDeviceQueueCreateInfo>	queueCreateInfo{};

	queueCreateInfo.emplace_back(VkDeviceQueueCreateInfo{
		VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		nullptr,
		0,
		queueFamilyIndices.graphicsFamily,
		1,
		&queuePriority});

	if (!queueFamilyIndices.isSame()) {
		queueCreateInfo.emplace_back(VkDeviceQueueCreateInfo{
			VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
			nullptr,
			0,
			queueFamilyIndices.presentFamily,
			1,
			&queuePriority});
	}

	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.queueCreateInfoCount = queueCreateInfo.size();
	createInfo.pQueueCreateInfos = queueCreateInfo.data();
	createInfo.pEnabledFeatures = &deviceFeatures;
	createInfo.enabledExtensionCount = 1;
	createInfo.ppEnabledExtensionNames = deviceExtensions;

	if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &device) != VK_SUCCESS)
		throw std::runtime_error("Failed to create logical device");

	vkGetDeviceQueue(device, queueFamilyIndices.graphicsFamily, 0, &graphicsQueue);
	vkGetDeviceQueue(device, queueFamilyIndices.presentFamily, 0, &presentQueue);
}

void	Program::createSwapChain() {
	SwapChainSupportDetails		support = querySwapChainSupport(physicalDevice, surface);
	VkSurfaceFormatKHR			surfaceFormat = chooseSwapChainSurfaceFormat(support.formats);
	VkPresentModeKHR			presentMode = chooseSwapChainPresentMode(support.presentModes);
	VkExtent2D					extent = chooseSwapChainExtent(support.capabilities, window);

	uint32_t					imageCount = support.capabilities.minImageCount + 1;
	if (support.capabilities.maxImageCount > 0
		&& imageCount > support.capabilities.maxImageCount)
		imageCount = support.capabilities.maxImageCount;

	uint32_t					indices[]
		= { queueFamilyIndices.graphicsFamily, queueFamilyIndices.presentFamily };
	VkSharingMode				sharingMode;
	if (queueFamilyIndices.graphicsFamily != queueFamilyIndices.presentFamily)
		sharingMode = VK_SHARING_MODE_CONCURRENT;
	else
		sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	swapChainImageFormat = surfaceFormat.format;
	swapChainExtent = extent;

	VkSwapchainCreateInfoKHR	createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	createInfo.surface = surface;
	createInfo.minImageCount = imageCount;
	createInfo.imageFormat = surfaceFormat.format;
	createInfo.imageColorSpace = surfaceFormat.colorSpace;
	createInfo.imageExtent = extent;
	createInfo.imageArrayLayers = 1;
	createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	createInfo.imageSharingMode = sharingMode;
	if (sharingMode == VK_SHARING_MODE_CONCURRENT) {
		createInfo.queueFamilyIndexCount = 2;
		createInfo.pQueueFamilyIndices = indices;
	}
	else {
		createInfo.queueFamilyIndexCount = 0;
		createInfo.pQueueFamilyIndices = nullptr;
	}
	createInfo.preTransform = support.capabilities.currentTransform;
	createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	createInfo.presentMode = presentMode;
	createInfo.clipped = VK_TRUE;
	createInfo.oldSwapchain = VK_NULL_HANDLE;

	if (vkCreateSwapchainKHR(device, &createInfo, nullptr, &swapChain) != VK_SUCCESS)
		throw std::runtime_error("Failed to create SwapChain");

	uint32_t					image;
	if (vkGetSwapchainImagesKHR(device, swapChain, &image, nullptr) != VK_SUCCESS)
		throw std::runtime_error("Failed to query swapchain images");
	swapChainImages.resize(image, VK_NULL_HANDLE);
	if (vkGetSwapchainImagesKHR(device, swapChain, &image, swapChainImages.data()) != VK_SUCCESS)
		throw std::runtime_error("Failed to query swapchain images");
	imagesInFlight.assign(swapChainImages.size(), VK_NULL_HANDLE);
}

void	Program::createImageViews() {
	swapChainImageViews.resize(swapChainImages.size(), VK_NULL_HANDLE);
	for (size_t i = 0; i < swapChainImages.size(); ++i) {
		VkImageViewCreateInfo	createInfo{};

		createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		createInfo.image = swapChainImages[i];
		createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		createInfo.format = swapChainImageFormat;
		createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		createInfo.subresourceRange.baseMipLevel = 0;
		createInfo.subresourceRange.levelCount = 1;
		createInfo.subresourceRange.baseArrayLayer = 0;
		createInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(device, &createInfo, nullptr, &swapChainImageViews[i]) != VK_SUCCESS)
			throw std::runtime_error("Failed to create Image View");
	}
}

void	Program::createRenderPass() {
	VkAttachmentDescription	colorAttachment{};

	colorAttachment.format = swapChainImageFormat;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	VkAttachmentReference	colorAttachmentRef{};

	colorAttachmentRef.attachment = 0;
	colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkAttachmentDescription	depthAttachment{};

	depthAttachment.format = VK_FORMAT_D32_SFLOAT;
	depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	VkAttachmentReference	depthAttachmentRef{};

	depthAttachmentRef.attachment = 1;
	depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	VkSubpassDescription	subpass{};

	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorAttachmentRef;
	subpass.pDepthStencilAttachment = &depthAttachmentRef;

	VkSubpassDependency		dependency{};

	dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	dependency.dstSubpass = 0;
	dependency.srcStageMask =
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
		VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
	dependency.srcAccessMask = 0;
	dependency.dstStageMask =
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
		VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
	dependency.dstAccessMask =
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	VkAttachmentDescription	attachments[]
	 = { colorAttachment, depthAttachment };

	VkRenderPassCreateInfo	createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	createInfo.attachmentCount = 2;
	createInfo.pAttachments = attachments;
	createInfo.subpassCount = 1;
	createInfo.pSubpasses = &subpass;
	createInfo.dependencyCount = 1;
	createInfo.pDependencies = &dependency;

	if (vkCreateRenderPass(device, &createInfo, nullptr, &renderPass) != VK_SUCCESS)
		throw std::runtime_error("Failed to create render pass");
}

uint32_t	Program::findMemoryType(uint32_t const & typeFilter, VkMemoryPropertyFlags const & properties) {
	VkPhysicalDeviceMemoryProperties	memoryProperties{};

	vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
	for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
		if ((typeFilter & (1u << i))
			&& (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties)
			return (i);
	}

	throw std::runtime_error("Failed to find suitable memory type");
}

void	Program::createDepthRessources() {
	depthImages.resize(swapChainImages.size(), VK_NULL_HANDLE);
	depthImageMemories.resize(swapChainImages.size(), VK_NULL_HANDLE);
	depthImageViews.resize(swapChainImages.size(), VK_NULL_HANDLE);

	for (size_t i = 0; i < depthImages.size(); ++i) {
		VkImageCreateInfo	createInfo{};

		createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		createInfo.imageType = VK_IMAGE_TYPE_2D;
		createInfo.format = VK_FORMAT_D32_SFLOAT;
		createInfo.extent
			= VkExtent3D{swapChainExtent.width, swapChainExtent.height, 1};
		createInfo.mipLevels = 1;
		createInfo.arrayLayers = 1;
		createInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		createInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		createInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		createInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		if (vkCreateImage(device, &createInfo, nullptr, &depthImages[i])
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to create depth Image");

		VkMemoryRequirements	memoryRequirements{};
		vkGetImageMemoryRequirements(device, depthImages[i], &memoryRequirements);

		VkMemoryAllocateInfo	allocateInfo{};

		allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocateInfo.allocationSize = memoryRequirements.size;
		allocateInfo.memoryTypeIndex = findMemoryType(
			memoryRequirements.memoryTypeBits,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		
		if (vkAllocateMemory(device, &allocateInfo, nullptr, &depthImageMemories[i])
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to allocate depth image memory");
		
		if (vkBindImageMemory(device, depthImages[i], depthImageMemories[i], 0)
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to bind depth image memory");

		VkImageViewCreateInfo	viewCreateInfo{};

		viewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewCreateInfo.image = depthImages[i];
		viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewCreateInfo.format = VK_FORMAT_D32_SFLOAT;
		viewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		viewCreateInfo.subresourceRange.baseMipLevel = 0;
		viewCreateInfo.subresourceRange.levelCount = 1;
		viewCreateInfo.subresourceRange.baseArrayLayer = 0;
		viewCreateInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(device, &viewCreateInfo, nullptr, &depthImageViews[i])
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to create depth image view");
	}
}

void	Program::createFrameBuffers() {
	frameBuffers.resize(swapChainImageViews.size(), VK_NULL_HANDLE);
	for (size_t i = 0; i < frameBuffers.size(); ++i) {
		VkFramebufferCreateInfo	createInfo{};
		VkImageView				attachments[] = {
			swapChainImageViews[i],
			depthImageViews[i]
		};
		createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		createInfo.renderPass = renderPass;
		createInfo.width = swapChainExtent.width;
		createInfo.height = swapChainExtent.height;
		createInfo.attachmentCount = 2;
		createInfo.pAttachments = attachments;
		createInfo.layers = 1;

		if (vkCreateFramebuffer(device, &createInfo, nullptr, &frameBuffers[i]) != VK_SUCCESS)
			throw std::runtime_error("Failed to create a framebuffer");
	}
}

VkShaderModule	Program::createShaderModule(std::vector<uint32_t> const & code) {
	VkShaderModuleCreateInfo	createInfo{};
	VkShaderModule				shaderModule = VK_NULL_HANDLE;

	createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.pCode = code.data();
	createInfo.codeSize = code.size() * sizeof(uint32_t);

	if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
		throw std::runtime_error("Failed to create Shader Module");
	
	return (shaderModule);
}

void	Program::createGraphicsPipeline() {
	VkPipelineShaderStageCreateInfo			vertexShaderStageCreateInfo{};
	VkPipelineShaderStageCreateInfo			fragmentShaderStageCreateInfo{};

	vertexShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertexShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	vertexShaderStageCreateInfo.module = createShaderModule(readSpirvFile("srcs/shaders/shader.vert.spv"));
	vertexShaderStageCreateInfo.pName = "main";

	fragmentShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragmentShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragmentShaderStageCreateInfo.module = createShaderModule(readSpirvFile("srcs/shaders/shader.frag.spv"));
	fragmentShaderStageCreateInfo.pName = "main";

	VkPipelineShaderStageCreateInfo 		shaderStagesCreateInfo[]
		= { vertexShaderStageCreateInfo, fragmentShaderStageCreateInfo };

	VkVertexInputBindingDescription			vertexInputBindingDescription{};

	vertexInputBindingDescription.binding = 0;
	vertexInputBindingDescription.stride = sizeof(Vertex);
	vertexInputBindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	VkVertexInputAttributeDescription		vertexInputAttributeDescription[3]{};

	vertexInputAttributeDescription[0].binding = 0;
	vertexInputAttributeDescription[0].location = 0;
	vertexInputAttributeDescription[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexInputAttributeDescription[0].offset = 0;

	vertexInputAttributeDescription[1].binding = 0;
	vertexInputAttributeDescription[1].location = 1;
	vertexInputAttributeDescription[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexInputAttributeDescription[1].offset = sizeof(float) * 3;

	vertexInputAttributeDescription[2].binding = 0;
	vertexInputAttributeDescription[2].location = 2;
	vertexInputAttributeDescription[2].format = VK_FORMAT_R32G32_SFLOAT;
	vertexInputAttributeDescription[2].offset = sizeof(float) * 6;

	VkPipelineVertexInputStateCreateInfo	vertexInputStateCreateInfo{};

	vertexInputStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertexInputStateCreateInfo.vertexBindingDescriptionCount = 1;
	vertexInputStateCreateInfo.pVertexBindingDescriptions
		= &vertexInputBindingDescription;
	vertexInputStateCreateInfo.vertexAttributeDescriptionCount = 3;
	vertexInputStateCreateInfo.pVertexAttributeDescriptions =
		vertexInputAttributeDescription;
	
	VkPipelineInputAssemblyStateCreateInfo	pipelineInputAssemblyStateCreateInfo{};

	pipelineInputAssemblyStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	pipelineInputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	pipelineInputAssemblyStateCreateInfo.primitiveRestartEnable = VK_FALSE;

	VkViewport								viewport;

	viewport.x = 0;
	viewport.y = 0;
	viewport.width = static_cast<float>(swapChainExtent.width);
	viewport.height = static_cast<float>(swapChainExtent.height);
	viewport.minDepth = 0.0;
	viewport.maxDepth = 1.0;

	VkRect2D								scissorRect;

	scissorRect.extent = swapChainExtent;
	scissorRect.offset.x = 0;
	scissorRect.offset.y = 0;

	VkPipelineViewportStateCreateInfo		viewportStatecreateInfo{};

	viewportStatecreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportStatecreateInfo.viewportCount = 1;
	viewportStatecreateInfo.pViewports = &viewport;
	viewportStatecreateInfo.scissorCount = 1;
	viewportStatecreateInfo.pScissors = &scissorRect;

	VkPipelineRasterizationStateCreateInfo	rasterizationStateCreateInfo{};

	rasterizationStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizationStateCreateInfo.depthClampEnable = VK_FALSE;
	rasterizationStateCreateInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterizationStateCreateInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterizationStateCreateInfo.cullMode = VK_CULL_MODE_NONE;
	rasterizationStateCreateInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterizationStateCreateInfo.depthBiasEnable = VK_FALSE;
	rasterizationStateCreateInfo.depthBiasConstantFactor = 0.0f;
	rasterizationStateCreateInfo.depthBiasSlopeFactor = 0.0f;
	rasterizationStateCreateInfo.depthBiasClamp = 0.0f;
	rasterizationStateCreateInfo.lineWidth = 1.0f;

	VkPipelineMultisampleStateCreateInfo	multisampleStateCreateInfo{};

	multisampleStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisampleStateCreateInfo.sampleShadingEnable = VK_FALSE;
	multisampleStateCreateInfo.minSampleShading = 0.0f;
	multisampleStateCreateInfo.pSampleMask = nullptr;
	multisampleStateCreateInfo.alphaToCoverageEnable = VK_FALSE;
	multisampleStateCreateInfo.alphaToOneEnable = VK_FALSE;

	VkPipelineDepthStencilStateCreateInfo	depthStencilStateCreateInfo{};

	depthStencilStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencilStateCreateInfo.depthTestEnable = VK_TRUE;
	depthStencilStateCreateInfo.depthWriteEnable = VK_TRUE;
	depthStencilStateCreateInfo.depthCompareOp = VK_COMPARE_OP_LESS;
	depthStencilStateCreateInfo.depthBoundsTestEnable = VK_FALSE;
	depthStencilStateCreateInfo.stencilTestEnable = VK_FALSE;

	VkPushConstantRange						pushConstantRange{};

	pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	pushConstantRange.offset = 0;
	pushConstantRange.size = sizeof(Mat4);

	VkPipelineLayoutCreateInfo				layoutCreateInfo{};

	layoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutCreateInfo.pushConstantRangeCount = 1;
	layoutCreateInfo.pPushConstantRanges = &pushConstantRange;
	
	if (vkCreatePipelineLayout(device, &layoutCreateInfo, nullptr, &pipelineLayout)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create pipeline layout");

	VkPipelineColorBlendAttachmentState		colorBlendAttachment{};

	colorBlendAttachment.blendEnable = VK_FALSE;
	colorBlendAttachment.colorWriteMask =
		VK_COLOR_COMPONENT_R_BIT |
		VK_COLOR_COMPONENT_G_BIT |
		VK_COLOR_COMPONENT_B_BIT |
		VK_COLOR_COMPONENT_A_BIT;

	VkPipelineColorBlendStateCreateInfo		colorBlendStateCreateInfo{};

	colorBlendStateCreateInfo.sType
		= VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlendStateCreateInfo.logicOpEnable = VK_FALSE;
	colorBlendStateCreateInfo.attachmentCount = 1;
	colorBlendStateCreateInfo.pAttachments = &colorBlendAttachment;

	VkGraphicsPipelineCreateInfo			createInfo{};

	createInfo.sType
		= VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	createInfo.stageCount = 2;
	createInfo.pStages = shaderStagesCreateInfo;
	createInfo.pVertexInputState = &vertexInputStateCreateInfo;
	createInfo.pInputAssemblyState = &pipelineInputAssemblyStateCreateInfo;
	createInfo.pViewportState = &viewportStatecreateInfo;
	createInfo.pRasterizationState = &rasterizationStateCreateInfo;
	createInfo.pMultisampleState = &multisampleStateCreateInfo;
	createInfo.pDepthStencilState = &depthStencilStateCreateInfo;
	createInfo.pColorBlendState = &colorBlendStateCreateInfo;
	createInfo.layout = pipelineLayout;
	createInfo.renderPass = renderPass;
	createInfo.subpass = 0;
	createInfo.basePipelineHandle = VK_NULL_HANDLE;
	createInfo.basePipelineIndex = -1;

	VkResult result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1,
		&createInfo, nullptr, &graphicsPipeline);
		
	vkDestroyShaderModule(device, vertexShaderStageCreateInfo.module, nullptr);
	vkDestroyShaderModule(device, fragmentShaderStageCreateInfo.module, nullptr);

	if (result != VK_SUCCESS)
		throw std::runtime_error("Failed to create graphics pipeline");
}

void	Program::createCommandPool() {
	VkCommandPoolCreateInfo	createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	createInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	createInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily;

	if (vkCreateCommandPool(device, &createInfo, nullptr, &commandPool)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create command pool");
}

void	Program::createCommandBuffers() {
	commandBuffers.resize(frameBuffers.size());
	VkCommandBufferAllocateInfo	allocateInfo{};

	allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocateInfo.commandPool = commandPool;
	allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocateInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());

	if (vkAllocateCommandBuffers(device, &allocateInfo, commandBuffers.data())
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to allocate command buffers");
}

void	Program::createVertexBuffer() {
	VkBufferCreateInfo			createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	createInfo.size = vertices.size() * sizeof(Vertex);
	createInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(device, &createInfo, nullptr, &vertexBuffer)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create vertex buffer");

	VkMemoryRequirements		memoryRequirements{};

	vkGetBufferMemoryRequirements(device, vertexBuffer, &memoryRequirements);

	VkMemoryAllocateInfo		allocateInfo{};

	allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocateInfo.allocationSize = memoryRequirements.size;
	allocateInfo.memoryTypeIndex = findMemoryType(
		memoryRequirements.memoryTypeBits,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		);
	
	if (vkAllocateMemory(device, &allocateInfo, nullptr, &vertexBufferMemory)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to allocate vertex buffer memory");
	
	if (vkBindBufferMemory(device, vertexBuffer, vertexBufferMemory, 0)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to bind vertex buffer memory");

	VkBuffer					stagingBuffer = VK_NULL_HANDLE;
	VkBufferCreateInfo			stagingBufferCreateInfo{};

	stagingBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	stagingBufferCreateInfo.size = vertices.size() * sizeof(Vertex);
	stagingBufferCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	stagingBufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(device, &stagingBufferCreateInfo, nullptr, &stagingBuffer)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create staging vertex buffer");

	VkDeviceMemory				stagingBufferMemory = VK_NULL_HANDLE;
	VkMemoryRequirements		stagingMemoryRequirements{};

	vkGetBufferMemoryRequirements(device, stagingBuffer, &stagingMemoryRequirements);

	VkMemoryAllocateInfo		stagingAllocateInfo{};

	stagingAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	stagingAllocateInfo.allocationSize = stagingMemoryRequirements.size;
	stagingAllocateInfo.memoryTypeIndex = findMemoryType(
		stagingMemoryRequirements.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
	
	if (vkAllocateMemory(device, &stagingAllocateInfo, nullptr, &stagingBufferMemory)
		!= VK_SUCCESS) {
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to allocate staging vertex buffer memory");
	}
	
	if (vkBindBufferMemory(device, stagingBuffer, stagingBufferMemory, 0)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to bind staging vertex buffer memory");
	}

	void						*data;

	if (vkMapMemory(device, stagingBufferMemory, 0, VK_WHOLE_SIZE, 0, &data)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to map memory");
	}

	memcpy(data, vertices.data(), vertices.size() * sizeof(Vertex));
	vkUnmapMemory(device, stagingBufferMemory);

	VkCommandBuffer				tmpBuffer = VK_NULL_HANDLE;
	VkCommandBufferAllocateInfo	tmpBufferInfo{};

	tmpBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	tmpBufferInfo.commandPool = commandPool;
	tmpBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	tmpBufferInfo.commandBufferCount = 1;

	if (vkAllocateCommandBuffers(device, &tmpBufferInfo, &tmpBuffer)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to allocate command buffer");	
	}

	VkCommandBufferBeginInfo	beginInfo{};

	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	if (vkBeginCommandBuffer(tmpBuffer, &beginInfo)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to begin command buffer");
	}
	
	VkBufferCopy				copyRegion{};

	copyRegion.dstOffset = 0;
	copyRegion.srcOffset = 0;
	copyRegion.size = vertices.size() * sizeof(Vertex);
	vkCmdCopyBuffer(tmpBuffer, stagingBuffer, vertexBuffer, 1, &copyRegion);

	if (vkEndCommandBuffer(tmpBuffer)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to end command buffer");
	}

	VkSubmitInfo				submitInfo{};

	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &tmpBuffer;

	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to submit commands to queue");
	}

	if (vkQueueWaitIdle(graphicsQueue) != VK_SUCCESS)
		throw std::runtime_error("Failed to wait for GPU");

	vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
	vkDestroyBuffer(device, stagingBuffer, nullptr);
	vkFreeMemory(device, stagingBufferMemory, nullptr);
}

void	Program::createIndexBuffer() {
	VkBufferCreateInfo			createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	createInfo.size = indices.size() * sizeof(uint32_t);
	createInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
	createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(device, &createInfo, nullptr, &indexBuffer)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create index buffer");

	VkMemoryRequirements		memoryRequirements{};

	vkGetBufferMemoryRequirements(device, indexBuffer, &memoryRequirements);

	VkMemoryAllocateInfo		allocateInfo{};

	allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocateInfo.allocationSize = memoryRequirements.size;
	allocateInfo.memoryTypeIndex = findMemoryType(
		memoryRequirements.memoryTypeBits,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		);
	
	if (vkAllocateMemory(device, &allocateInfo, nullptr, &indexBufferMemory)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to allocate index buffer memory");
	
	if (vkBindBufferMemory(device, indexBuffer, indexBufferMemory, 0)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to bind index buffer memory");

	VkBuffer					stagingBuffer = VK_NULL_HANDLE;
	VkBufferCreateInfo			stagingBufferCreateInfo{};

	stagingBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	stagingBufferCreateInfo.size = indices.size() * sizeof(uint32_t);
	stagingBufferCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	stagingBufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(device, &stagingBufferCreateInfo, nullptr, &stagingBuffer)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to create staging index buffer");

	VkDeviceMemory				stagingBufferMemory = VK_NULL_HANDLE;
	VkMemoryRequirements		stagingMemoryRequirements{};

	vkGetBufferMemoryRequirements(device, stagingBuffer, &stagingMemoryRequirements);

	VkMemoryAllocateInfo		stagingAllocateInfo{};

	stagingAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	stagingAllocateInfo.allocationSize = stagingMemoryRequirements.size;
	stagingAllocateInfo.memoryTypeIndex = findMemoryType(
		stagingMemoryRequirements.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
	
	if (vkAllocateMemory(device, &stagingAllocateInfo, nullptr, &stagingBufferMemory)
		!= VK_SUCCESS) {
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to allocate staging index buffer memory");
	}
	
	if (vkBindBufferMemory(device, stagingBuffer, stagingBufferMemory, 0)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to bind staging index buffer memory");
	}

	void						*data;

	if (vkMapMemory(device, stagingBufferMemory, 0, VK_WHOLE_SIZE, 0, &data)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to map memory");
	}

	memcpy(data, indices.data(), indices.size() * sizeof(uint32_t));
	vkUnmapMemory(device, stagingBufferMemory);

	VkCommandBuffer				tmpBuffer = VK_NULL_HANDLE;
	VkCommandBufferAllocateInfo	tmpBufferInfo{};

	tmpBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	tmpBufferInfo.commandPool = commandPool;
	tmpBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	tmpBufferInfo.commandBufferCount = 1;

	if (vkAllocateCommandBuffers(device, &tmpBufferInfo, &tmpBuffer)
		!= VK_SUCCESS) {
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to allocate command buffer");	
	}

	VkCommandBufferBeginInfo	beginInfo{};

	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	if (vkBeginCommandBuffer(tmpBuffer, &beginInfo)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to begin command buffer");
	}
	
	VkBufferCopy				copyRegion{};

	copyRegion.dstOffset = 0;
	copyRegion.srcOffset = 0;
	copyRegion.size = indices.size() * sizeof(uint32_t);
	vkCmdCopyBuffer(tmpBuffer, stagingBuffer, indexBuffer, 1, &copyRegion);

	if (vkEndCommandBuffer(tmpBuffer)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to end command buffer");
	}

	VkSubmitInfo				submitInfo{};

	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &tmpBuffer;

	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE)
		!= VK_SUCCESS) {
		vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		throw std::runtime_error("Failed to submit commands to queue");
	}

	if (vkQueueWaitIdle(graphicsQueue) != VK_SUCCESS)
		throw std::runtime_error("Failed to wait for GPU");

	vkFreeCommandBuffers(device, commandPool, 1, &tmpBuffer);
	vkDestroyBuffer(device, stagingBuffer, nullptr);
	vkFreeMemory(device, stagingBufferMemory, nullptr);
}

void	Program::recordCommandBuffer(uint32_t imageIndex, Mat4 const & mvp) {
	if (vkResetCommandBuffer(commandBuffers[imageIndex], 0) != VK_SUCCESS)
		throw std::runtime_error("Failed to reset command buffer");

	VkCommandBufferBeginInfo	beginInfo{};

	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	if (vkBeginCommandBuffer(commandBuffers[imageIndex], &beginInfo)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to begin command buffer");

	VkClearValue				clearValues[2]{};
	clearValues[0].color.float32[0] = 0.8f;
	clearValues[0].color.float32[1] = 0.5f;
	clearValues[0].color.float32[2] = 0.65f;
	clearValues[0].color.float32[3] = 1.0f;
	clearValues[1].depthStencil.depth = 1.0f;
	clearValues[1].depthStencil.stencil = 0;
	VkRenderPassBeginInfo		renderPassBeginInfo{};

	renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	renderPassBeginInfo.renderPass = renderPass;
	renderPassBeginInfo.framebuffer = frameBuffers[imageIndex];
	renderPassBeginInfo.renderArea.offset = {0, 0};
	renderPassBeginInfo.renderArea.extent = swapChainExtent;
	renderPassBeginInfo.clearValueCount = 2;
	renderPassBeginInfo.pClearValues = clearValues;

	vkCmdBeginRenderPass(commandBuffers[imageIndex],
		&renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
	vkCmdBindPipeline(commandBuffers[imageIndex],
		VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);
	vkCmdPushConstants(commandBuffers[imageIndex], pipelineLayout,
		VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(Mat4), &mvp);
	VkDeviceSize				offset = 0;
	vkCmdBindVertexBuffers(commandBuffers[imageIndex], 0, 1, &vertexBuffer, &offset);
	vkCmdBindIndexBuffer(commandBuffers[imageIndex], indexBuffer, 0, VK_INDEX_TYPE_UINT32);
	vkCmdDrawIndexed(commandBuffers[imageIndex],
		static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

	vkCmdEndRenderPass(commandBuffers[imageIndex]);
	if (vkEndCommandBuffer(commandBuffers[imageIndex]) != VK_SUCCESS)
		throw std::runtime_error("Failed to end command buffer");
}

void	Program::createRenderFinishedSemaphores() {
	renderFinishedSemaphores.resize(swapChainImages.size(), VK_NULL_HANDLE);

	VkSemaphoreCreateInfo	semaphoreCreateInfo{};

	semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	for (VkSemaphore & semaphore : renderFinishedSemaphores) {
		if (vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &semaphore)
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to create semaphore");
	}
}

void	Program::createSyncObjects() {
	imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
	inFlightFences.resize(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);

	VkSemaphoreCreateInfo	semaphoreCreateInfo{};

	semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	for (VkSemaphore & semaphore : imageAvailableSemaphores) {
		if (vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &semaphore)
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to create semaphore");
	}

	VkFenceCreateInfo		fenceCreateInfo{};

	fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for (VkFence & fence : inFlightFences) {
		if (vkCreateFence(device, &fenceCreateInfo, nullptr, &fence)
			!= VK_SUCCESS)
			throw std::runtime_error("Failed to create fence");
	}

	createRenderFinishedSemaphores();
}

void	Program::cleanupSwapChain() {
	vkFreeCommandBuffers(device, commandPool,
		static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
	commandBuffers.clear();
	for (VkFramebuffer const & frameBuffer : frameBuffers) {
		vkDestroyFramebuffer(device, frameBuffer, nullptr);
	}
	frameBuffers.clear();
	vkDestroyPipeline(device, graphicsPipeline, nullptr);
	graphicsPipeline = VK_NULL_HANDLE;
	vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
	vkDestroyRenderPass(device, renderPass, nullptr);
	renderPass = VK_NULL_HANDLE;
	for (size_t i = 0; i < depthImages.size(); ++i) {
		vkDestroyImageView(device, depthImageViews[i], nullptr);
		vkDestroyImage(device, depthImages[i], nullptr);
		vkFreeMemory(device, depthImageMemories[i], nullptr);
	}
	depthImageViews.clear();
	depthImages.clear();
	depthImageMemories.clear();
	for (VkImageView const & imageView : swapChainImageViews) {
		vkDestroyImageView(device, imageView, nullptr);
	}
	swapChainImageViews.clear();
	vkDestroySwapchainKHR(device, swapChain, nullptr);
	swapChain = VK_NULL_HANDLE;
	swapChainImages.clear();
	for (VkSemaphore const & semaphore : renderFinishedSemaphores) {
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	renderFinishedSemaphores.clear();
}

void	Program::recreateSwapChain() {
	int	width = 0;
	int	height = 0;

	while (true) {
		glfwGetFramebufferSize(window, &width, &height);
		if (width != 0 && height != 0) break ;
		glfwWaitEvents();
	}

	if (vkDeviceWaitIdle(device) != VK_SUCCESS)
		throw std::runtime_error("Fail to wait for device idle");

	cleanupSwapChain();
	createSwapChain();
	createImageViews();
	createRenderPass();
	createGraphicsPipeline();
	createDepthRessources();
	createFrameBuffers();
	createCommandBuffers();
	createRenderFinishedSemaphores();
}

void	Program::drawFrame() {
	if (vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX)
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to wait for fences");

	uint32_t				imageIndex;
	VkResult				result;
	result = vkAcquireNextImageKHR(device, swapChain, UINT64_MAX,
		imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);
	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		recreateSwapChain();
		return ;
	} else if (result != VK_SUBOPTIMAL_KHR && result != VK_SUCCESS) {
		throw std::runtime_error("Failed to acquire a swapchain image");
	}

	if (imagesInFlight[imageIndex] != VK_NULL_HANDLE) {
		if (vkWaitForFences(device, 1, &imagesInFlight[imageIndex],
			VK_TRUE, UINT64_MAX)
			!= VK_SUCCESS) {
			throw std::runtime_error("Failed to wait for image fence");
		}
	}

	imagesInFlight[imageIndex] = inFlightFences[currentFrame];

	Mat4	model = modelMatrix(
		translationX, translationY, translationZ,
		rotation,
		1.0f, 1.0f, 1.0f
	);

	Mat4	view = viewMatrix(
		0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f
	);

	Mat4	projection = projectionMatrix(
		FOV,
		static_cast<float>(swapChainExtent.width)
		/ static_cast<float>(swapChainExtent.height),
		0.1f,
		100.0f
	);

	Mat4	mvp = multiplyMatrix(projection, multiplyMatrix(view, model));

	recordCommandBuffer(imageIndex, mvp);

	VkSubmitInfo			submitInfo{};
	VkPipelineStageFlags	waitDstStageMask
		= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &imageAvailableSemaphores[currentFrame];
	submitInfo.pWaitDstStageMask = &waitDstStageMask;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffers[imageIndex];
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &renderFinishedSemaphores[imageIndex];
	
	if (vkResetFences(device, 1, &inFlightFences[currentFrame])
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to reset fence");
	
	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame])
		!= VK_SUCCESS)
		throw std::runtime_error("Failed to submit command buffer to queue");

	VkPresentInfoKHR		presentInfo{};
	VkResult				presentResult;

	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &renderFinishedSemaphores[imageIndex];
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &swapChain;
	presentInfo.pImageIndices = &imageIndex;

	presentResult = vkQueuePresentKHR(presentQueue, &presentInfo);

	if (presentResult != VK_SUCCESS
		&& presentResult != VK_SUBOPTIMAL_KHR
		&& presentResult != VK_ERROR_OUT_OF_DATE_KHR)
		throw std::runtime_error("Failed to present swapchain image");

	if (presentResult == VK_SUBOPTIMAL_KHR
		|| presentResult == VK_ERROR_OUT_OF_DATE_KHR
		|| result == VK_SUBOPTIMAL_KHR)
		recreateSwapChain();

	currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void	Program::updateRotation(float speed, float deltaTime) {
	float	deltaAngle = speed * deltaTime;

	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationYMatrix(-deltaAngle), rotation);
	}
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationYMatrix(deltaAngle), rotation);
	}
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationXMatrix(-deltaAngle), rotation);
	}
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationXMatrix(deltaAngle), rotation);
	}
	if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationZMatrix(-deltaAngle), rotation);
	}
	if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
		rotation = multiplyMatrix(rotationZMatrix(deltaAngle), rotation);
	}
}

void	Program::updateTranslation(float speed, float deltaTime) {
	if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) {
		translationY -= speed * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) {
		translationY += speed * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) {
		translationX -= speed * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) {
		translationX += speed * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) {
		translationZ -= speed * deltaTime;
	}
	if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) {
		translationZ += speed * deltaTime;
	}
}

void	Program::loadOBJ(char const * path) {
	std::ifstream	file(path);

	if (!file.is_open())
		throw std::runtime_error("Failed to open OBJ file");

	std::vector<float>	tmpPositions;
	std::vector<float>	tmpUVs;
	std::vector<bool>	vertexHasUV;
	std::string			line;
	size_t				triangleIndex = 0;

	while (std::getline(file, line)) {
		std::istringstream	stream(line);
		std::string			type;

		stream >> type;
		if (type == "v") {
			float	x, y, z;

			if (!(stream >> x >> y >> z))
				throw std::runtime_error("Invalid OBJ position");
			tmpPositions.push_back(x);
			tmpPositions.push_back(y);
			tmpPositions.push_back(z);
		} else if (type == "vt") {
			float	u, v;

			if (!(stream >> u >> v))
				throw std::runtime_error("Invalid OBJ texture coordinate");
			tmpUVs.push_back(u);
			tmpUVs.push_back(v);
		} else if (type == "f") {
			std::vector<std::string>	faceVertices;
			std::string					vertex;

			while (stream >> vertex)
				faceVertices.push_back(vertex);

			if (faceVertices.size() < 3) {
				continue ;
			}

			for (size_t i = 1; i < faceVertices.size() - 1; ++i) {
				std::string	triangle[3] = {faceVertices[0], faceVertices[i], faceVertices[i + 1]};
				float		color = 0.0f + static_cast<float>(triangleIndex % 6) * 0.06f;

				for (size_t j = 0; j < 3; ++j) {
					std::istringstream	vstream(triangle[j]);
					std::string			pos, uv;

					std::getline(vstream, pos, '/');
					std::getline(vstream, uv, '/');

					int					rawPos = std::stoi(pos);
					if (rawPos == 0)
						throw std::runtime_error("Invalid OBJ position Index");
					int					posCount = static_cast<int>(tmpPositions.size() / 3);
					int					posIndex = (rawPos > 0)
						? (rawPos - 1) : (posCount + rawPos);

					int					uvIndex = -1;
					if (!uv.empty()) {
						int				rawUV = std::stoi(uv);
						if (rawUV == 0)
							throw std::runtime_error("Invalid OBJ UV index");
						int				uvCount = static_cast<int>(tmpUVs.size() / 2);
						uvIndex = (rawUV > 0)
							? (rawUV - 1) : (uvCount + rawUV);
					}

					if ((posIndex < 0 || posIndex >= static_cast<int>(tmpPositions.size() / 3))
						|| (!uv.empty() && (uvIndex < 0
						|| uvIndex >= static_cast<int>(tmpUVs.size() / 2))))
						throw std::runtime_error("Invalid OBJ position or OBJ uv reference");

					Vertex			vertex{};

					vertex.x = tmpPositions[posIndex * 3];
					vertex.y = tmpPositions[(posIndex * 3) + 1];
					vertex.z = tmpPositions[(posIndex * 3) + 2];

					vertex.r = color;
					vertex.g = color;
					vertex.b = color;

					if (uvIndex >= 0) {
						vertex.u = tmpUVs[uvIndex * 2];
						vertex.v = tmpUVs[(uvIndex * 2) + 1];
					} else {
						vertex.u = 0.0f;
						vertex.v = 0.0f;
					}

					indices.push_back(static_cast<uint32_t>(vertices.size()));
					vertices.push_back(vertex);
					vertexHasUV.push_back(uvIndex >= 0);
				}
				++triangleIndex;
			}
		}
	}
	if (file.bad())
		throw std::runtime_error("Failed to read OBJ file");
	if (vertices.empty())
		throw std::runtime_error("OBJ contains no geometry");
	float	minX = vertices[0].x;
	float	maxX = vertices[0].x;
	float	minY = vertices[0].y;
	float	maxY = vertices[0].y;
	float	minZ = vertices[0].z;
	float	maxZ = vertices[0].z;

	for (size_t i = 1; i < vertices.size(); ++i) {
		if (vertices[i].x < minX) minX = vertices[i].x;
		if (vertices[i].x > maxX) maxX = vertices[i].x;
		if (vertices[i].y < minY) minY = vertices[i].y;
		if (vertices[i].y > maxY) maxY = vertices[i].y;
		if (vertices[i].z < minZ) minZ = vertices[i].z;
		if (vertices[i].z > maxZ) maxZ = vertices[i].z;
	}

	for (Vertex & vertex : vertices) {
		vertex.x -= (minX + maxX) / 2.0f;
		vertex.y -= (minY + maxY) / 2.0f;
		vertex.z -= (minZ + maxZ) / 2.0f;
	}

	float	sizeX = maxX - minX;
	float	sizeY = maxY - minY;
	float	sizeZ = maxZ - minZ;
	float	largestDimension = sizeX;
	if (sizeY > largestDimension)
		largestDimension = sizeY;
	if (sizeZ > largestDimension)
		largestDimension = sizeZ;
	translationZ = -largestDimension * 1.5f;

	for (size_t i = 0; i < vertices.size(); ++i) {
		if (vertexHasUV[i])
			continue ;
		if (sizeX < sizeY && sizeX < sizeZ) {
			vertices[i].u = (vertices[i].y + sizeY / 2.0f) / sizeY;
			vertices[i].v = (vertices[i].z + sizeZ / 2.0f) / sizeZ;
		} else if (sizeY < sizeZ) {
			vertices[i].u = (vertices[i].x + sizeX / 2.0f) / sizeX;
			vertices[i].v = (vertices[i].z + sizeZ / 2.0f) / sizeZ;
		} else {
			vertices[i].u = (vertices[i].x + sizeX / 2.0f) / sizeX;
			vertices[i].v = (vertices[i].y + sizeY / 2.0f) / sizeY;
		}
	}
}

static uint16_t	read16bits(char const * bytes) {
	uint16_t	b0 = static_cast<uint8_t>(bytes[0]);
	uint16_t	b1 = static_cast<uint8_t>(bytes[1]);
	return (b0 | b1 << 8);
}

static uint32_t	read32bits(char const * bytes) {
	uint32_t	b0 = static_cast<uint8_t>(bytes[0]);
	uint32_t	b1 = static_cast<uint8_t>(bytes[1]);
	uint32_t	b2 = static_cast<uint8_t>(bytes[2]);
	uint32_t	b3 = static_cast<uint8_t>(bytes[3]);
	return (b0 | b1 << 8 | b2 << 16 | b3 << 24);
}

void	Program::loadBMP(char const * path) {
	std::ifstream	file(path, std::ios::binary);

	if (!file.is_open())
		throw std::runtime_error("Failed to open BMP file");

	char	fileHeader[14];

	if (!file.read(fileHeader, 14))
		throw std::runtime_error("Failed to read BMP file header");

	if (fileHeader[0] != 'B' || fileHeader[1] != 'M')
		throw std::runtime_error("Invalid BMP file");

	uint32_t	offset = read32bits(&fileHeader[10]);

	char	dibHeader[40];

	if (!file.read(dibHeader, 40))
		throw std::runtime_error("Failed to read BMP DIB header");

	uint32_t	dibSize = read32bits(&dibHeader[0]);
	int32_t		width = static_cast<int32_t>(read32bits(&dibHeader[4]));
	int32_t		height = static_cast<int32_t>(read32bits(&dibHeader[8]));
	uint16_t	planes = read16bits(&dibHeader[12]);
	uint16_t	bitsPerPixel = read16bits(&dibHeader[14]);
	uint32_t	compression = read32bits(&dibHeader[16]);

	if (dibSize != 40 || width <= 0 || height == 0
		|| planes != 1 || (bitsPerPixel != 24 && bitsPerPixel != 32)
		|| compression != 0)
		throw std::runtime_error("Unsupported BMP format");

	if (offset < 54)
		throw std::runtime_error("Invalid BMP pixel offset");

	size_t	bytesPerPixel = bitsPerPixel / 8;
	size_t	rowBytes = static_cast<size_t>(width) * bytesPerPixel;
	size_t	rowStride = ((rowBytes + 3) / 4) * 4;

	if (height == -2147483648)
		throw std::runtime_error("Invalid BMP height");

	texture.width = static_cast<uint32_t>(width);
	texture.height = static_cast<uint32_t>(height < 0 ? -height : height);
	texture.pixels.resize(static_cast<size_t>(width) * height * 3);

	file.seekg(offset, std::ios::beg);

	if (!file)
		throw std::runtime_error("Failed to seek to BMP pixel data");

	std::vector<uint8_t>	row(rowStride);
	for (uint32_t y = 0; y < texture.height; ++y) {
		if (!file.read(reinterpret_cast<char *>(row.data()),
			static_cast<std::streamsize>(rowStride)))
			throw std::runtime_error("Failed to read BMP pixel data");
		uint32_t	destinationY = (height > 0) ? texture.height - 1 - y : y;
		for (uint32_t x = 0; x < texture.width; ++x) {
			size_t	sourceIndex = static_cast<size_t>(x) * bytesPerPixel;
			size_t	destinationIndex
				= (static_cast<size_t>(destinationY) * texture.width + x) * 3;
			
			texture.pixels[destinationIndex] = row[sourceIndex + 2];
			texture.pixels[destinationIndex + 1] = row[sourceIndex + 1];
			texture.pixels[destinationIndex + 2] = row[sourceIndex];
		}
	}
}

void	Program::createTextureImage() {
	size_t					pixeLCount
		= static_cast<size_t>(texture.width) * texture.height;
	std::vector<uint8_t>	rgbaPixels(pixeLCount * 4);
	for (size_t i = 0; i < pixeLCount; ++i) {
		rgbaPixels[i * 4] = texture.pixels[i * 3];
		rgbaPixels[i * 4 + 1] = texture.pixels[i * 3 + 1];
		rgbaPixels[i * 4 + 2] = texture.pixels[i * 3 + 2];
		rgbaPixels[i * 4 + 3] = 255;
	}

	VkDeviceSize	imageSize = static_cast<VkDeviceSize>(rgbaPixels.size());
	VkBuffer		
}

VkCommandBuffer	Program::beginSingleTimeCommands() {
	VkCommandBufferAllocateInfo	allocateInfo{};

	allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocateInfo.commandPool = commandPool;
	allocateInfo.commandBufferCount = 1;

	VkCommandBuffer	commandBuffer;
	vkAllocateCommandBuffers(device, &allocateInfo, &commandBuffer);

	VkCommandBufferBeginInfo	beginInfo{};

	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	vkBeginCommandBuffer(commandBuffer, &beginInfo);

	return (commandBuffer);
}

void	Program::endSingleTimeCommands(VkCommandBuffer commandBuffer) {
	vkEndCommandBuffer(commandBuffer);

	VkSubmitInfo	submitInfo{};

	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffer;

	vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
	vkQueueWaitIdle(graphicsQueue);

	vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
}