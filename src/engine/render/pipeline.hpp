#pragma once

#include <fstream>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "swapchain.hpp"
#include "geometry.hpp"


namespace Render
{
    class Pipeline
    {
      public:
        Pipeline();
        void init(GraphicalDevice* device, Swapchain* swapchain);
        void refresh(Swapchain* swapchain);
        void destroy();

        const VkPipeline&       pipeline();
        const VkPipelineLayout& layout();
        const VkDescriptorSetLayout& descriptorSetLayout();

      private:
        GraphicalDevice* p_device;
        Swapchain* p_swapchain;
        VkDescriptorSetLayout m_descriptorSetLayout;
        VkPipelineLayout m_layout;
        VkPipeline       m_pipeline;

        VkResult createDescriptorSetLayout();
        VkResult createShader(std::vector<char> code, VkShaderModule& shader);
        void     createPipeline();
    };
};
