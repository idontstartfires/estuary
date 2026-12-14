#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <log/log.hpp>
#include <vector>
#include <chrono>
#include <stdio.h>

#include "device.hpp"
#include "buffer.hpp"
#include "swapchain.hpp"
#include "pipeline.hpp"
#include "geometry.hpp"

namespace Render
{
    class Renderer
    {
      public:
        Renderer();
        void init(SDL_Window* window);
        void drawFrame();
        void windowResized();
        void destroy();

      private:
        GraphicalDevice m_device;
        Swapchain m_swapchain;
        Pipeline m_pipeline;

        bool m_windowChanged = false;
        bool refreshSwapchain();

        VkDescriptorPool m_descriptorPool;
        VkResult initDescriptorPool();

        std::vector<VkCommandBuffer> m_commandBuffers;
        VkCommandBuffer& commandBuffer();
        VkResult initCommandBuffers();

        std::vector<VkDescriptorSet> m_descriptorSets;
        VkDescriptorSet& descriptorSet();
        void initDescriptorSets();

        uint32_t m_imageIndex;
        VkResult beginFrame();
        VkResult endFrame();
        VkResult renderPass();

        Model m_model;
        void initModel();
        Buffer& uniformBuffer(Model& model);

        Texture texture;
    };
};
