#include "device.hpp"

namespace Render
{
    GraphicalDevice::GraphicalDevice()
    {}

    GraphicalDevice::~GraphicalDevice()
    {}

    SDL_Window* GraphicalDevice::window()  const
    {
        return m_window;
    }

    const VkSurfaceKHR& GraphicalDevice::surface() const
    {
        return m_surface;
    }

    const VkPhysicalDevice& GraphicalDevice::physical() const
    {
        return m_gpu;
    }

    const VkDevice& GraphicalDevice::logical() const
    {
        return m_device;
    }

    const VkCommandPool& GraphicalDevice::commandPool() const
    {
        return m_commandPool;
    }

    const VkPhysicalDeviceProperties& GraphicalDevice::physicalProperties() const
    {
        return m_gpuProperties;
    }

    const VkPhysicalDeviceMemoryProperties& GraphicalDevice::memoryProperties() const
    {
        return m_memoryProperties;
    }

    const SwapchainSupport& GraphicalDevice::swapchainSupport() const
    {
        return m_swapchainSupport;
    }

    void GraphicalDevice::init(SDL_Window* window)
    {
        m_window = window;
        initInstance();
        initSurface();
        initGPU();
        initDevice();
        initCommandPool();
    }

    void GraphicalDevice::initInstance()
    {
        LOG_info("initializing renderer instance");

        VkApplicationInfo appInfo{
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = "Traveler",
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName = "No Engine",
            .engineVersion = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion = VK_API_VERSION_1_0
        };

        std::vector<const char*> extensions = getRequiredExtensions();
        VkInstanceCreateInfo instanceInfo {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pApplicationInfo = &appInfo
        };

        VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo;
        const bool enableValidation = Debug::addValidationLayers(instanceInfo, debugCreateInfo);
        if (enableValidation) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        } else {
            LOG_warn("VK_LAYER_KHRONOS_validation is unavailable. Continuing without Vulkan validation.");
        }
        instanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        instanceInfo.ppEnabledExtensionNames = extensions.data();

        if (vkCreateInstance(&instanceInfo, nullptr, &m_instance) != VK_SUCCESS) {
            throw std::runtime_error("could not create vulkan instance");
        }

        if (enableValidation) {
            Debug::initDebugMessenger(m_instance, m_debugMessenger);
            LOG_info("Vulkan validation enabled");
        }
    }

    void GraphicalDevice::initSurface()
    {
        LOG_info("initializing renderer surface");
        if (!SDL_Vulkan_CreateSurface(m_window, m_instance, &m_surface)) {
            throw std::runtime_error("could not create vulkan surface");
        }
    }

    void GraphicalDevice::initGPU()
    {
        LOG_info("initializing renderer physical device");

        uint32_t physicalDeviceCount = 0;
        vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, nullptr);

        if (physicalDeviceCount == 0) {
            throw std::runtime_error("no GPU with Vulkan support");
        }

        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, physicalDevices.data());

        for (const VkPhysicalDevice& physicalDevice : physicalDevices) {
            if (isDeviceSuitable(physicalDevice)) {
                m_gpu = physicalDevice;
                break;
            }
        }
        if (m_gpu == VK_NULL_HANDLE) {
            throw std::runtime_error("failed to find a suitable GPU");
        }
        vkGetPhysicalDeviceProperties(m_gpu, &m_gpuProperties);
        vkGetPhysicalDeviceMemoryProperties(m_gpu, &m_memoryProperties);
    }

    void GraphicalDevice::initDevice()
    {
        LOG_info("initializing renderer logical device");

        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        std::set<uint32_t> uniqueQueueFamilies = {
            m_queueFamilyIndices.graphicsFamily.value(),
            m_queueFamilyIndices.presentFamily.value()
        };

        float queuePriority = 1.0f;

        for (uint32_t queueFamily : uniqueQueueFamilies) {
            VkDeviceQueueCreateInfo queueCreateInfo{
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .queueFamilyIndex = queueFamily,
                .queueCount = 1,
                .pQueuePriorities = &queuePriority
            };
            queueCreateInfos.push_back(queueCreateInfo);
        }

        VkPhysicalDeviceFeatures deviceEnabledFeatures {
            .samplerAnisotropy = VK_TRUE
        };

        VkDeviceCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
            .pQueueCreateInfos = queueCreateInfos.data(),
            .enabledLayerCount = 0,
            .enabledExtensionCount = static_cast<uint32_t>(DEVICE_EXTENSIONS.size()),
            .ppEnabledExtensionNames = DEVICE_EXTENSIONS.data(),
            .pEnabledFeatures = &deviceEnabledFeatures
        };

        if (vkCreateDevice(m_gpu, &createInfo, nullptr, &m_device) != VK_SUCCESS) {
            throw std::runtime_error("failed to create logical device");
        }

        vkGetDeviceQueue(m_device, m_queueFamilyIndices.graphicsFamily.value(),
                         0, &m_graphicsQueue);
        vkGetDeviceQueue(m_device, m_queueFamilyIndices.presentFamily.value(),
                         0, &m_presentQueue);

        m_bufferManager.init(this);
        m_imageManager.init(this);
    }

    VkResult GraphicalDevice::initCommandPool()
    {
        VkCommandPoolCreateInfo poolInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            .queueFamilyIndex = m_queueFamilyIndices.graphicsFamily.value(),
        };

        return vkCreateCommandPool(m_device, &poolInfo, nullptr, &m_commandPool);
    }

    void GraphicalDevice::destroy()
    {
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
        vkDestroyDevice(m_device, nullptr);
        if (m_debugMessenger != VK_NULL_HANDLE) {
            Debug::destroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
            m_debugMessenger = VK_NULL_HANDLE;
        }
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        vkDestroyInstance(m_instance, nullptr);
    }

    const BufferManager& GraphicalDevice::buffman() const
    {
        return m_bufferManager;
    }

    const ImageManager& GraphicalDevice::imageman() const
    {
        return m_imageManager;
    }

    std::vector<const char*> GraphicalDevice::getRequiredExtensions()
    {
        uint32_t extensionCount;
        SDL_Vulkan_GetInstanceExtensions(m_window, &extensionCount, nullptr);
        std::vector<const char *> extensions(extensionCount);
        SDL_Vulkan_GetInstanceExtensions(m_window, &extensionCount, extensions.data());

        return extensions;
    }

    bool GraphicalDevice::checkDeviceExtensionSupport(VkPhysicalDevice physicalDevice)
    {
        uint32_t extensionCount;
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);

        std::vector<VkExtensionProperties> availableExtensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableExtensions.data());

        std::set<std::string> requiredExtensions(
            DEVICE_EXTENSIONS.begin(), DEVICE_EXTENSIONS.end()
        );

        for (const auto& extension : availableExtensions) {
            requiredExtensions.erase(extension.extensionName);
        }

        return requiredExtensions.empty();
    }

    QueueFamilyIndices GraphicalDevice::findQueueFamilies(VkPhysicalDevice physicalDevice)
    {
        QueueFamilyIndices indices;
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);

        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies.data());

        int i = 0;
        for (const auto& queueFamily : queueFamilies) {
            if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
                indices.graphicsFamily = i;

            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, m_surface, &presentSupport);
            if (presentSupport)
                indices.presentFamily = i;

            if (indices.suitable())
                break;

            i++;
        }
        return indices;
    }

    SwapchainSupport GraphicalDevice::querySwapchainSupport(VkPhysicalDevice physicalDevice)
    {
        SwapchainSupport swapchainSupport{};

        if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            physicalDevice, m_surface, &swapchainSupport.capabilities
        ) != VK_SUCCESS) {
            return {};
        }

        uint32_t formatCount = 0;
        if (vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, m_surface, &formatCount, nullptr)
                != VK_SUCCESS || formatCount == 0) {
            return {};
        }
        swapchainSupport.formats.resize(formatCount);
        if (vkGetPhysicalDeviceSurfaceFormatsKHR(
            physicalDevice, m_surface, &formatCount, swapchainSupport.formats.data()
        ) != VK_SUCCESS) {
            return {};
        }
        swapchainSupport.formats.resize(formatCount);

        uint32_t presentModeCount = 0;
        if (vkGetPhysicalDeviceSurfacePresentModesKHR(
            physicalDevice, m_surface, &presentModeCount, nullptr
        ) != VK_SUCCESS || presentModeCount == 0) {
            return {};
        }
        swapchainSupport.presentModes.resize(presentModeCount);
        if (vkGetPhysicalDeviceSurfacePresentModesKHR(
            physicalDevice, m_surface, &presentModeCount, swapchainSupport.presentModes.data()
        ) != VK_SUCCESS) {
            return {};
        }
        swapchainSupport.presentModes.resize(presentModeCount);

        return swapchainSupport;
    }

    bool GraphicalDevice::isDeviceSuitable(VkPhysicalDevice physicalDevice)
    {
        vkGetPhysicalDeviceFeatures(physicalDevice, &m_gpuFeatures);

        m_queueFamilyIndices = findQueueFamilies(physicalDevice);
        m_swapchainSupport = querySwapchainSupport(physicalDevice);

        return m_queueFamilyIndices.suitable()
            && checkDeviceExtensionSupport(physicalDevice)
            && m_swapchainSupport.suitable()
            && m_gpuFeatures.samplerAnisotropy;
    }

    const QueueFamilyIndices& GraphicalDevice::queueFamilyIndices()
    {
        return m_queueFamilyIndices;
    }

    const VkQueue& GraphicalDevice::graphicsQueue() {
        return m_graphicsQueue;
    }
    const VkQueue& GraphicalDevice::presentQueue() {
        return m_presentQueue;
    }

    const VkSurfaceFormatKHR GraphicalDevice::surfaceFormat()
    {
        for (const VkSurfaceFormatKHR& format : m_swapchainSupport.formats) {
            if (format.format     == VK_FORMAT_B8G8R8A8_SRGB
             && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                return format;
            }
        }
        return m_swapchainSupport.formats[0];
    }

    const VkPresentModeKHR GraphicalDevice::presentMode() {
        for (const VkPresentModeKHR& presentMode : m_swapchainSupport.presentModes) {
            if (presentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
                return presentMode;
            }
        }
        return VK_PRESENT_MODE_FIFO_KHR;
    }

    const VkExtent2D GraphicalDevice::extent()
    {
        return m_extent;
    }

    bool GraphicalDevice::refreshSwapchainSupport()
    {
        int width = 0, height = 0;
        SDL_Vulkan_GetDrawableSize(m_window, &width, &height);
        if (width <= 0 || height <= 0) {
            return false;
        }

        auto support = querySwapchainSupport(m_gpu);
        if (!support.suitable()) {
            throw std::runtime_error("failed to refresh swapchain surface support");
        }

        const auto& capabilities = support.capabilities;
        VkExtent2D extent = capabilities.currentExtent;
        if (extent.width == UINT32_MAX) {
            extent = {
                std::clamp(static_cast<uint32_t>(width), capabilities.minImageExtent.width,
                           capabilities.maxImageExtent.width),
                std::clamp(static_cast<uint32_t>(height), capabilities.minImageExtent.height,
                           capabilities.maxImageExtent.height)
            };
        }
        if (extent.width == 0 || extent.height == 0) {
            return false;
        }

        m_swapchainSupport = std::move(support);
        m_extent = extent;
        return true;
    }

    VkFormat GraphicalDevice::findSupportedFormat(
        const std::vector<VkFormat>& candidates, VkImageTiling tiling,
        VkFormatFeatureFlags features)
    {
        for (VkFormat format : candidates) {
            VkFormatProperties formatProperties;
            vkGetPhysicalDeviceFormatProperties(m_gpu, format, &formatProperties);
            if (tiling == VK_IMAGE_TILING_LINEAR
             && (formatProperties.linearTilingFeatures & features) == features) {
                return format;
            }
            else if (tiling == VK_IMAGE_TILING_OPTIMAL
             && (formatProperties.optimalTilingFeatures & features) == features) {
                return format;
            }
        }
        throw std::runtime_error("failed to find supported format!");
    }

    void GraphicalDevice::waitIdle()
    {
        vkDeviceWaitIdle(m_device);
    }

    VkCommandBuffer GraphicalDevice::beginSingleTimeCommands() const
    {
        VkCommandBufferAllocateInfo allocInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = m_commandPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1,
        };

        VkCommandBuffer commandBuffer;
        vkAllocateCommandBuffers(m_device, &allocInfo, &commandBuffer);

        VkCommandBufferBeginInfo beginInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        };

        vkBeginCommandBuffer(commandBuffer, &beginInfo);

        return commandBuffer;
    }

    void GraphicalDevice::endSingleTimeCommands(VkCommandBuffer commandBuffer) const
    {
        vkEndCommandBuffer(commandBuffer);

        VkSubmitInfo submitInfo {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .commandBufferCount = 1,
            .pCommandBuffers = &commandBuffer,
        };

        vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, nullptr);
        vkQueueWaitIdle(m_graphicsQueue);

        vkFreeCommandBuffers(m_device, m_commandPool, 1, &commandBuffer);
    }

};
