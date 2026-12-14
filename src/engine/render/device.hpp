#pragma once

#include <log/log.hpp>

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vulkan/vulkan.h>

#include <vector>
#include <set>
#include <optional>

#include "debug.hpp"
#include "buffer.hpp"
#include "image.hpp"

namespace Render
{
    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;
        std::optional<uint32_t> computeFamily;
        std::optional<uint32_t> transferFamily;

        bool suitable() {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    struct SwapchainSupport {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;

        bool suitable() {
            return !formats.empty() && !presentModes.empty();
        }
    };

    class GraphicalDevice
    {
      public:
        GraphicalDevice();
        ~GraphicalDevice();

        SDL_Window*             window()      const;
        const VkSurfaceKHR&     surface()     const;
    	const VkPhysicalDevice& physical()    const;
    	const VkDevice&         logical()     const;
    	const VkCommandPool&    commandPool() const;

        const VkPhysicalDeviceProperties& physicalProperties() const;
        const VkPhysicalDeviceMemoryProperties& memoryProperties() const;
        const SwapchainSupport& swapchainSupport() const;

        void init(SDL_Window* window);
    	void destroy();

    	const BufferManager& buffman() const;
    	const ImageManager& imageman() const;

        const QueueFamilyIndices& queueFamilyIndices();
    	const VkQueue& graphicsQueue();
    	const VkQueue& presentQueue();

        const VkSurfaceFormatKHR surfaceFormat();
        const VkPresentModeKHR   presentMode();
        const VkExtent2D         extent();
        bool refreshSwapchainSupport();

        VkFormat findSupportedFormat(
            const std::vector<VkFormat>& candidates, VkImageTiling tiling,
            VkFormatFeatureFlags features);

        void waitIdle();

        VkCommandBuffer beginSingleTimeCommands() const;
        void endSingleTimeCommands(VkCommandBuffer commandBuffer) const;

      private:
        SDL_Window* m_window;
        VkInstance m_instance;
        VkSurfaceKHR m_surface;

    	VkPhysicalDevice                 m_gpu = VK_NULL_HANDLE;
    	VkPhysicalDeviceFeatures         m_gpuFeatures;
    	VkPhysicalDeviceProperties       m_gpuProperties;
    	VkPhysicalDeviceMemoryProperties m_memoryProperties;

        VkDevice m_device;
    	VkCommandPool m_commandPool = VK_NULL_HANDLE;

        VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;

        QueueFamilyIndices m_queueFamilyIndices;
        VkQueue m_graphicsQueue;
        VkQueue m_presentQueue;
        SwapchainSupport m_swapchainSupport;
        VkExtent2D m_extent{};

        BufferManager m_bufferManager;
        ImageManager m_imageManager;

        void initInstance();
        void initSurface();
        void initGPU();
        void initDevice();
        VkResult initCommandPool();

        const std::vector<const char*> DEVICE_EXTENSIONS = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        std::vector<const char*> getRequiredExtensions();
        bool checkDeviceExtensionSupport(VkPhysicalDevice physicalDevice);
        QueueFamilyIndices findQueueFamilies(VkPhysicalDevice physicalDevice);
        SwapchainSupport querySwapchainSupport(VkPhysicalDevice physicalDevice);
        bool isDeviceSuitable(VkPhysicalDevice physicalDevice);
    };
};
