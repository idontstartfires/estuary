#include "device.hpp"

namespace Render
{
    BufferManager::BufferManager()
    {}

    void BufferManager::init(GraphicalDevice* device)
    {
        p_device = device;
    }

    VkResult BufferManager::initialize(
        Buffer& buffer, VkDeviceSize size, VkBufferUsageFlags usageFlags) const
    {
        buffer.size = size;
        buffer.usageFlags = usageFlags;

        VkBufferCreateInfo createInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = usageFlags,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };

        return vkCreateBuffer(p_device->logical(), &createInfo, nullptr, &buffer.buffer);
    }

    void BufferManager::destroy(Buffer& buffer) const
    {
        if (buffer.buffer) {
            vkDestroyBuffer(p_device->logical(), buffer.buffer, nullptr);
        }
        if (buffer.memory) {
            vkFreeMemory(p_device->logical(), buffer.memory, nullptr);
        }
    }

    VkResult BufferManager::allocate(
        Buffer& buffer, VkMemoryPropertyFlags memoryPropertyFlags) const
    {
        VkMemoryRequirements memoryRequirements = getMemoryRequirements(buffer);
        buffer.alignment = memoryRequirements.alignment;

        uint32_t memoryTypeIndex = findMemoryType(
            memoryRequirements.memoryTypeBits, memoryPropertyFlags
        );

        VkMemoryAllocateInfo memAlloc = VkMemoryAllocateInfo {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = memoryRequirements.size,
            .memoryTypeIndex = memoryTypeIndex,
        };

        if (buffer.usageFlags & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
            VkMemoryAllocateFlagsInfoKHR allocFlagsInfo {
                .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO_KHR,
                .flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT_KHR,
            };
            memAlloc.pNext = &allocFlagsInfo;
        }

        vkAllocateMemory(p_device->logical(), &memAlloc, nullptr, &buffer.memory);
        return vkBindBufferMemory(p_device->logical(), buffer.buffer, buffer.memory, 0);
    }

    VkResult BufferManager::map(Buffer& buffer, VkDeviceSize size, VkDeviceSize offset) const
    {
        return vkMapMemory(
            p_device->logical(), buffer.memory, offset, buffer.size, 0, &buffer.mapped
        );
    }

    void BufferManager::unmap(Buffer& buffer) const
    {
        if (buffer.mapped) {
            vkUnmapMemory(p_device->logical(), buffer.memory);
            buffer.mapped = nullptr;
        }
    }

    VkResult BufferManager::bind(Buffer& buffer, VkDeviceSize offset) const
    {
        return vkBindBufferMemory(p_device->logical(), buffer.buffer, buffer.memory, offset);
    }

    void BufferManager::copy(Buffer& buffer, void* data) const
    {
        assert(buffer.mapped);
        memcpy(buffer.mapped, data, buffer.size);
    }

    void BufferManager::copy(
        VkCommandBuffer commandBuffer, Buffer& srcBuffer, Buffer& dstBuffer) const
    {
        VkBufferCopy copyRegion { .size = srcBuffer.size };
        vkCmdCopyBuffer(commandBuffer, srcBuffer.buffer, dstBuffer.buffer, 1, &copyRegion);
    }

    VkResult BufferManager::flush(Buffer& buffer, VkDeviceSize size, VkDeviceSize offset) const
    {
        VkMappedMemoryRange mappedRange = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = buffer.memory,
            .offset = offset,
            .size = size,
        };
        return vkFlushMappedMemoryRanges(p_device->logical(), 1, &mappedRange);
    }

    VkResult BufferManager::invalidate(
        Buffer& buffer, VkDeviceSize size, VkDeviceSize offset) const
    {
        VkMappedMemoryRange mappedRange = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = buffer.memory,
            .offset = offset,
            .size = size,
        };
        return vkInvalidateMappedMemoryRanges(p_device->logical(), 1, &mappedRange);
    }

    void BufferManager::setupDescriptor(
        Buffer& buffer, VkDeviceSize size, VkDeviceSize offset) const
    {
        buffer.descriptor.buffer = buffer.buffer;
        buffer.descriptor.range = size;
        buffer.descriptor.offset = offset;
    }

    VkMemoryRequirements BufferManager::getMemoryRequirements(Buffer& buffer) const
    {
        VkMemoryRequirements memoryRequirements;
        vkGetBufferMemoryRequirements(p_device->logical(), buffer.buffer, &memoryRequirements);
        return memoryRequirements;
    }

    uint32_t BufferManager::findMemoryType(
        uint32_t typeBits, VkMemoryPropertyFlags propertyFlags) const
    {
        VkPhysicalDeviceMemoryProperties memoryProperties = p_device->memoryProperties();
        for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++) {
            if (typeBits & 1 &&
                propertyFlags == (memoryProperties.memoryTypes[i].propertyFlags & propertyFlags)) {
                return i;
            }
            typeBits >>= 1;
        }
        throw std::runtime_error("Could not find a matching memory type");
    }

};
