#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <memory>

#include "device.hpp"
#include "image.hpp"

namespace Render
{
    const uint8_t MAX_FRAMES_IN_FLIGHT = 2;

    class Swapchain
    {
      public:
        Swapchain();
        void init(GraphicalDevice* device);
        void refresh();
        void destroyResources();
        void destroy();

        VkRenderPass renderPass();

        VkResult nextImage(uint32_t& imageIndex);
        void resetFences();
        void incrementFrame();

        const VkSwapchainKHR& swapchain();

        VkSemaphore& imageSemaphore();
        VkSemaphore& renderSemaphore();
        VkFence&     inFlightFence();

        const uint32_t currentFrame();
        const VkFramebuffer& framebuffer(uint32_t index);

      private:
        GraphicalDevice* p_device = nullptr;

        VkSwapchainKHR  m_swapchain = VK_NULL_HANDLE;

        uint32_t m_imageCount;
        VkFormat m_imageFormat;
        VkFormat m_depthFormat;
        std::vector<Image> m_images;
        std::vector<Image> m_depthImages;

        VkRenderPass m_renderPass;

        std::vector<VkFramebuffer> m_framebuffers;

        std::vector<VkSemaphore> m_imageSemaphores;
        std::vector<VkSemaphore> m_renderSemaphores;
        std::vector<VkFence>     m_inFlightFences;

        uint32_t m_currentFrame = 0;

        void createSwapchain();
        void createImages();
        VkResult createRenderPass();
        void createDepthResources();
        VkResult createFramebuffers();
        void createSyncObjects();
    };
};
