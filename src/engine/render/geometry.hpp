#pragma once

#include <vector>
#include <array>

#include <vulkan/vulkan.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include "buffer.hpp"

namespace Render
{
    struct Vertex
    {
        glm::vec3 pos;
        glm::vec3 color;
        glm::vec2 texCoord;

        static VkVertexInputBindingDescription getBindingDescription();
        static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions();
        bool operator == (const Vertex& other) const;
    };

    struct UniformBufferObject
    {
        glm::mat4 model;
        glm::mat4 view;
        glm::mat4 proj;
    };

    struct Model
    {
        uint32_t vertexCount;
        std::vector<Vertex> vertices{};
        Buffer   vertexBuffer;

        uint32_t indexCount;
        std::vector<uint32_t> indices{};
        Buffer   indexBuffer;

        std::vector<Buffer>   uniformBuffers;

        void load(const std::string fn);
    };

};

namespace std {
    template<> struct hash<Render::Vertex>
    {
        size_t operator () (Render::Vertex const& vertex) const;
    };
};
