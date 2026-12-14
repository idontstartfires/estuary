#pragma once

#include <assert.h>
#include <cstring>
#include <stdexcept>

#include <vulkan/vulkan.h>

namespace Render
{
    struct Buffer {

        VkBuffer       buffer  = VK_NULL_HANDLE;
        VkDeviceMemory memory  = VK_NULL_HANDLE;

        void* mapped           = nullptr;

        VkDeviceSize size      = 0;
        VkDeviceSize alignment = 0;

        VkDescriptorBufferInfo descriptor;
        VkBufferUsageFlags     usageFlags;
        VkMemoryPropertyFlags  memoryPropertyFlags;
    };

    class GraphicalDevice;

    class BufferManager
    {
      public:
        BufferManager();
        void init(GraphicalDevice* device);

        VkResult initialize(
            Buffer& buffer, VkDeviceSize size, VkBufferUsageFlags usageFlags) const;
        void destroy(Buffer& buffer) const;

        VkResult allocate(
            Buffer& buffer,
            VkMemoryPropertyFlags memoryPropertyFlags) const;

        VkResult map(
            Buffer& buffer, VkDeviceSize size=VK_WHOLE_SIZE, VkDeviceSize offset=0) const;
        void unmap(Buffer& buffer) const;
        VkResult bind(Buffer& buffer, VkDeviceSize offset=0) const;
        void copy(Buffer& buffer, void* data) const;
        void copy(VkCommandBuffer commandBuffer, Buffer& srcBuffer, Buffer& dstBuffer) const;

        VkResult flush(Buffer& buffer, VkDeviceSize size=VK_WHOLE_SIZE, VkDeviceSize offset=0) const;
        VkResult invalidate(
            Buffer& buffer, VkDeviceSize size=VK_WHOLE_SIZE, VkDeviceSize offset=0) const;
        void setupDescriptor(
            Buffer& buffer, VkDeviceSize size=VK_WHOLE_SIZE, VkDeviceSize offset=0) const;

        uint32_t findMemoryType(uint32_t typeBits, VkMemoryPropertyFlags propertyFlags) const;

      private:
        GraphicalDevice* p_device = nullptr;

        VkMemoryRequirements getMemoryRequirements(Buffer& buffer) const;
    };
};
