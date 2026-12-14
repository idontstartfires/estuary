#include "device.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace Render
{
    ImageManager::ImageManager()
    {}

    void ImageManager::init(GraphicalDevice* device)
    {
        p_device = device;
    }

    VkResult ImageManager::createImage(
        Image& image, uint32_t width, uint32_t height,
        VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage) const
    {
        image.imageHandled = true;
        VkImageCreateInfo imageInfo {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = format,
            .extent = { .width = width, .height = height, .depth = 1 },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = tiling,
            .usage = usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };

        return vkCreateImage(p_device->logical(), &imageInfo, nullptr, &image.image);
    }

    VkResult ImageManager::createView(
        Image& image, VkFormat format, VkImageAspectFlags aspectFlags) const
    {
        VkImageViewCreateInfo createInfo {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = image.image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = format,
            .subresourceRange = {
                .aspectMask = aspectFlags,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            }
        };
        return vkCreateImageView(p_device->logical(), &createInfo, nullptr, &image.view);
    }

    VkResult ImageManager::allocateMemory(
        Image& image, VkMemoryPropertyFlags propertyFlags) const
    {
        VkMemoryRequirements memoryRequirements;
        vkGetImageMemoryRequirements(p_device->logical(), image.image, &memoryRequirements);

        VkMemoryAllocateInfo allocInfo {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = memoryRequirements.size,
            .memoryTypeIndex = p_device->buffman().findMemoryType(
                memoryRequirements.memoryTypeBits, propertyFlags)
        };

        VkResult result;
        result = vkAllocateMemory(p_device->logical(), &allocInfo, nullptr, &image.memory);
        if (result == VK_SUCCESS) {
            result = vkBindImageMemory(p_device->logical(), image.image, image.memory, 0);
        }
        return result;
    }

    void ImageManager::destroyImage(Image& image) const
    {
        vkDestroyImageView(p_device->logical(), image.view, nullptr);
        if (image.imageHandled) {
            vkDestroyImage(p_device->logical(), image.image, nullptr);
        }
        if (image.memory != nullptr) {
            vkFreeMemory(p_device->logical(), image.memory, nullptr);
        }
    }

    void ImageManager::destroyTexture(Texture& texture) const
    {
        vkDestroySampler(p_device->logical(), texture.sampler, nullptr);
        vkDestroyImageView(p_device->logical(), texture.view, nullptr);

        vkDestroyImage(p_device->logical(), texture.image, nullptr);
        vkFreeMemory(p_device->logical(), texture.memory, nullptr);
    }

    void ImageManager::loadTexture(const char* fileName, Texture& texture) const
    {
        VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;
        int width, height, channels;
        stbi_uc* pixels = stbi_load(fileName, &width, &height, &channels, STBI_rgb_alpha);
        if (!pixels) {
            throw std::runtime_error("failed to load texture image!");
        }


        Buffer stagingBuffer;

        p_device->buffman().initialize(
            stagingBuffer, width * height * 4,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT
        );

        p_device->buffman().allocate(
            stagingBuffer,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        p_device->buffman().map(stagingBuffer);
        p_device->buffman().copy(stagingBuffer, pixels);
        p_device->buffman().unmap(stagingBuffer);

        createImage(
            texture, width, height,
            format, VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
        );
        allocateMemory(texture, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        transitionImageLayout(
            texture,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
        );
        copyBufferToImage(stagingBuffer, texture, {
            .width  = static_cast<uint32_t>(width),
            .height = static_cast<uint32_t>(height)
        });

        transitionImageLayout(
            texture,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        p_device->buffman().destroy(stagingBuffer);
        stbi_image_free(pixels);

        createView(texture, format, VK_IMAGE_ASPECT_COLOR_BIT);

        VkSamplerCreateInfo samplerInfo{
            .sType                   = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter               = VK_FILTER_LINEAR,
            .minFilter               = VK_FILTER_LINEAR,
            .mipmapMode              = VK_SAMPLER_MIPMAP_MODE_LINEAR,
            .addressModeU            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            .addressModeV            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            .addressModeW            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            .anisotropyEnable        = VK_TRUE,
            .maxAnisotropy           = p_device->physicalProperties().limits.maxSamplerAnisotropy,
            .compareEnable           = VK_FALSE,
            .compareOp               = VK_COMPARE_OP_ALWAYS,
            .minLod                  = 0.0f,
            .maxLod                  = 0.0f,
            .borderColor             = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
            .unnormalizedCoordinates = VK_FALSE
        };

        if (vkCreateSampler(p_device->logical(), &samplerInfo, nullptr, &texture.sampler) != VK_SUCCESS) {
            throw std::runtime_error("failed to create texture sampler!");
        }
    }

    void ImageManager::transitionImageLayout(
        Image image, VkImageLayout oldLayout, VkImageLayout newLayout) const
    {
        VkCommandBuffer commandBuffer = p_device->beginSingleTimeCommands();
        VkImageMemoryBarrier barrier {
            .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .oldLayout           = oldLayout,
            .newLayout           = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image               = image.image,
            .subresourceRange    = {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel   = 0,
                .levelCount     = 1,
                .baseArrayLayer = 0,
                .layerCount     = 1,
            }
        };

        VkPipelineStageFlags srcStage;
        VkPipelineStageFlags dstStage;

        if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED
         && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

            srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        }
        else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
              && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

            srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        }
        else {
            throw std::invalid_argument("unsupported layout transition!");
        }

        vkCmdPipelineBarrier(
            commandBuffer,
            srcStage, dstStage,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier
        );

        p_device->endSingleTimeCommands(commandBuffer);
    }

    void ImageManager::copyBufferToImage(Buffer& buffer, Image& image, VkExtent2D extent) const
    {

        VkCommandBuffer commandBuffer = p_device->beginSingleTimeCommands();

        VkBufferImageCopy region {
            .bufferOffset = 0,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
            .imageOffset = {0, 0, 0},
            .imageExtent = {.width = extent.width, .height = extent.height, .depth = 1}
        };

        vkCmdCopyBufferToImage(
            commandBuffer,
            buffer.buffer,
            image.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1,
            &region
        );

        p_device->endSingleTimeCommands(commandBuffer);
    }
};
