#pragma once

#include <stdexcept>

#include <vulkan/vulkan.h>

#include "buffer.hpp"

namespace Render
{
    struct Image
    {
        VkImage        image;
        VkImageView    view;
        VkDeviceMemory memory = VK_NULL_HANDLE;

        bool imageHandled = false;
    };

    struct Texture: public Image
    {
        VkSampler sampler;
    };

    class ImageManager
    {
      public:
        ImageManager();
        void init(GraphicalDevice* device);

        VkResult createImage(
            Image& image, uint32_t width, uint32_t height,
            VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage) const;

        VkResult createView(Image& image, VkFormat format, VkImageAspectFlags aspectFlags) const;

        VkResult allocateMemory(
            Image& image, VkMemoryPropertyFlags propertyFlags) const;

        void destroyImage(Image& image) const;

        void loadTexture(const char* fileName, Texture& texture) const;
        void destroyTexture(Texture& texture) const;

        void transitionImageLayout(
            Image image, VkImageLayout oldLayout, VkImageLayout newLayout) const;
        void copyBufferToImage(Buffer& buffer, Image& image, VkExtent2D extent) const;

      private:
        GraphicalDevice* p_device = nullptr;
    };
};

