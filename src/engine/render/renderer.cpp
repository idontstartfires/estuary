#include "renderer.hpp"

namespace Render
{
    Renderer::Renderer()
    {}

    void Renderer::init(SDL_Window* window)
    {
        SDL_Vulkan_LoadLibrary(nullptr);

        LOG_info("initializing device...");
        m_device.init(window);
        LOG_info("initializing swapchain...");
        if (!m_device.refreshSwapchainSupport()) {
            throw std::runtime_error("cannot initialize swapchain with an empty drawable");
        }
        m_swapchain.init(&m_device);
        LOG_info("initializing pipeline...");
        m_pipeline.init(&m_device, &m_swapchain);
        LOG_info("initializing model...");
        initModel();
        LOG_info("initializing texture...");
        m_device.imageman().loadTexture("data/textures/grass.png", texture);
        LOG_info("initializing descriptors...");
        initDescriptorPool();
        initDescriptorSets();
        LOG_info("initializing command buffers...");
        initCommandBuffers();
        LOG_info("renderer initialization complete");
    }

    void Renderer::initModel()
    {
        m_model.load("data/models/icosphere.obj");

        LOG_info("model with {} vertices and {} indices loades",
                 m_model.vertexCount, m_model.indexCount);

        // init vertex buffer
        Buffer stagingBuffer;
        VkDeviceSize bufferSize = sizeof(Vertex) * m_model.vertexCount;
        m_device.buffman().initialize(
            stagingBuffer, bufferSize,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT
        );
        m_device.buffman().allocate(
            stagingBuffer,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        m_device.buffman().map( stagingBuffer);
        m_device.buffman().copy(stagingBuffer, m_model.vertices.data());
        m_device.buffman().unmap(stagingBuffer);

        m_device.buffman().initialize(
            m_model.vertexBuffer, bufferSize,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT
        );
        m_device.buffman().allocate(
            m_model.vertexBuffer,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
        );
        VkCommandBuffer commandBuffer = m_device.beginSingleTimeCommands();
        m_device.buffman().copy(commandBuffer, stagingBuffer, m_model.vertexBuffer);
        m_device.endSingleTimeCommands(commandBuffer);
        m_device.buffman().destroy(stagingBuffer);

        // init index buffer
        bufferSize = sizeof(m_model.indices[0]) * m_model.indexCount;
        m_device.buffman().initialize(
            stagingBuffer, bufferSize,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT
        );
        m_device.buffman().allocate(
            stagingBuffer,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        m_device.buffman().map( stagingBuffer);
        m_device.buffman().copy(stagingBuffer, m_model.indices.data());
        m_device.buffman().unmap(stagingBuffer);

        m_device.buffman().initialize(
            m_model.indexBuffer, bufferSize,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
        );
        m_device.buffman().allocate(
            m_model.indexBuffer,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
        );
        commandBuffer = m_device.beginSingleTimeCommands();
        m_device.buffman().copy(commandBuffer, stagingBuffer, m_model.indexBuffer);
        m_device.endSingleTimeCommands(commandBuffer);
        m_device.buffman().destroy(stagingBuffer);

        m_model.uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);
        bufferSize = sizeof(UniformBufferObject);
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            m_device.buffman().initialize(
                m_model.uniformBuffers[i], bufferSize,
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
            );
            m_device.buffman().allocate(
                m_model.uniformBuffers[i],
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
            );
        }
    }

    VkResult Renderer::initDescriptorPool() {

        std::array<VkDescriptorPoolSize, 2> poolSizes {};
        poolSizes[0] = {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT)
        };
        poolSizes[1] = {
            .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT)
        };

        VkDescriptorPoolCreateInfo poolInfo {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT),
            .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
            .pPoolSizes = poolSizes.data(),
        };
        return vkCreateDescriptorPool(m_device.logical(), &poolInfo, nullptr, &m_descriptorPool);
    }

    void Renderer::initDescriptorSets() {

        std::vector<VkDescriptorSetLayout> layouts(
            MAX_FRAMES_IN_FLIGHT, m_pipeline.descriptorSetLayout()
        );

        VkDescriptorSetAllocateInfo allocInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = m_descriptorPool,
            .descriptorSetCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT),
            .pSetLayouts = layouts.data(),
        };

        m_descriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
        if (vkAllocateDescriptorSets(m_device.logical(), &allocInfo, m_descriptorSets.data()) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate descriptor sets!");
        }

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            VkDescriptorBufferInfo bufferInfo {
                .buffer = m_model.uniformBuffers[i].buffer,
                .offset = 0,
                .range = m_model.uniformBuffers[i].size,
            };
            VkDescriptorImageInfo imageInfo {
                .sampler = texture.sampler,
                .imageView = texture.view,
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            };

            std::array<VkWriteDescriptorSet, 2> descriptorWrites {};
            descriptorWrites[0] = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = m_descriptorSets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .pBufferInfo = &bufferInfo
            };
            descriptorWrites[1] = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = m_descriptorSets[i],
                .dstBinding = 1,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo = &imageInfo
            };

            vkUpdateDescriptorSets(
                m_device.logical(), static_cast<uint32_t>(descriptorWrites.size()),
                descriptorWrites.data(), 0, nullptr
            );
        }
    }

    VkResult Renderer::initCommandBuffers()
    {
        m_commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

        VkCommandBufferAllocateInfo allocInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = m_device.commandPool(),
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = MAX_FRAMES_IN_FLIGHT,
        };

        return vkAllocateCommandBuffers(m_device.logical(), &allocInfo, m_commandBuffers.data());
    }


    bool Renderer::refreshSwapchain()
    {
        if (!m_device.refreshSwapchainSupport()) {
            return false;
        }
        m_device.waitIdle();

        m_pipeline.destroy();
        m_swapchain.refresh();
        m_pipeline.refresh(&m_swapchain);
        m_windowChanged = false;
        return true;
    }

    VkResult Renderer::beginFrame()
    {
        if (m_windowChanged && !refreshSwapchain()) {
            return VK_NOT_READY;
        }

        VkResult result = m_swapchain.nextImage(m_imageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            m_windowChanged = true;
            return result;
        }
        if (result == VK_NOT_READY || result == VK_TIMEOUT) {
            return result;
        }
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            throw std::runtime_error(fmt::format("failed to acquire swapchain image ({})",
                                                 static_cast<int>(result)));
        }
        m_swapchain.resetFences();
        vkResetCommandBuffer(commandBuffer(), 0);

        VkCommandBufferBeginInfo beginInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        };

        return vkBeginCommandBuffer(commandBuffer(), &beginInfo);
    }

    VkResult Renderer::endFrame()
    {
        VkResult result = vkEndCommandBuffer(commandBuffer());
        if (result != VK_SUCCESS) {
            return result;
        }

        VkSemaphore waitSemaphores[] = {m_swapchain.imageSemaphore()};
        VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
        VkSemaphore signalSemaphores[] = {m_swapchain.renderSemaphore()};

        VkSubmitInfo submitInfo {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = waitSemaphores,
            .pWaitDstStageMask = waitStages,
            .commandBufferCount = 1,
            .pCommandBuffers = &commandBuffer(),
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = signalSemaphores,
        };

        result = vkQueueSubmit(
            m_device.graphicsQueue(), 1, &submitInfo, m_swapchain.inFlightFence()
        );
        if (result != VK_SUCCESS) {
            return result;
        }

        VkSwapchainKHR swapchains[] = {m_swapchain.swapchain()};

        VkPresentInfoKHR presentInfo {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = signalSemaphores,
            .swapchainCount = 1,
            .pSwapchains = swapchains,
            .pImageIndices = &m_imageIndex,
        };

        result = vkQueuePresentKHR(m_device.presentQueue(), &presentInfo);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
            m_windowChanged = true;
        }
        return result;
    }

    VkResult Renderer::renderPass()
    {
        static auto startTime = std::chrono::high_resolution_clock::now();
        auto currentTime = std::chrono::high_resolution_clock::now();
        float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

        UniformBufferObject ubo {};
        ubo.model = glm::rotate(
            glm::mat4(1.0f),
            time / 5 * glm::radians(90.0f),
            glm::vec3(0.0f, 0.0f, 1.0f)
        );
        ubo.view = glm::lookAt(
            glm::vec3(2.0f, 2.0f, 2.0f),
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 0.0f, 1.0f)
        );
        ubo.proj = glm::perspective(
            glm::radians(45.0f),
            (float) m_device.extent().width / (float) m_device.extent().height,
            0.1f,
            10.0f
        );
        ubo.proj[1][1] *= -1;

        m_device.buffman().map(uniformBuffer(m_model));
        m_device.buffman().copy(uniformBuffer(m_model), &ubo);
        m_device.buffman().unmap(uniformBuffer(m_model));

        std::array<VkClearValue, 2> clearValues {};
        clearValues[0].color = {{0.024f, 0.027f, 0.031f, 1.0f}};
        clearValues[1].depthStencil = {1.0f, 0};

        VkRenderPassBeginInfo renderPassInfo {
            .sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass      = m_swapchain.renderPass(),
            .framebuffer     = m_swapchain.framebuffer(m_imageIndex),
            .renderArea      = {
                .offset = {0, 0},
                .extent = m_device.extent(),
            },
            .clearValueCount = static_cast<uint32_t>(clearValues.size()),
            .pClearValues    = clearValues.data(),
        };

        vkCmdBeginRenderPass(commandBuffer(), &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdBindPipeline(
                commandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.pipeline()
            );

            VkBuffer vertexBuffers[] = { m_model.vertexBuffer.buffer };
            VkDeviceSize offsets[] = {0};

            vkCmdBindVertexBuffers(
                commandBuffer(), 0, 1, vertexBuffers, offsets);
            vkCmdBindIndexBuffer(
                commandBuffer(), m_model.indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
            vkCmdBindDescriptorSets(
                commandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS,
                m_pipeline.layout(), 0, 1, &descriptorSet(), 0, nullptr);
            vkCmdDrawIndexed(
                commandBuffer(), static_cast<uint32_t>(m_model.indexCount), 1, 0, 0, 0);
        vkCmdEndRenderPass(commandBuffer());
        return VK_SUCCESS;
    }

    void Renderer::drawFrame()
    {
        VkResult result = beginFrame();
        if (result != VK_SUCCESS) {
            // swapchain needed to be refreshed
            return;
        }
        result = renderPass();
        if (result != VK_SUCCESS) {
            return;
        }
        result = endFrame();
        if (result != VK_SUCCESS) {
            return;
        }
        m_swapchain.incrementFrame();
    }

    void Renderer::windowResized()
    {
        m_windowChanged = true;
    }

    void Renderer::destroy()
    {
        m_device.waitIdle();

        m_pipeline.destroy();
        m_swapchain.destroy();

        vkDestroyDescriptorPool(m_device.logical(), m_descriptorPool, nullptr);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            m_device.buffman().destroy(m_model.uniformBuffers[i]);
        }
        m_device.buffman().destroy(m_model.indexBuffer);
        m_device.imageman().destroyTexture(texture);
        m_device.buffman().destroy(m_model.vertexBuffer);

        m_device.destroy();

        SDL_Vulkan_UnloadLibrary();
    }

    VkCommandBuffer& Renderer::commandBuffer()
    {
        return m_commandBuffers[m_swapchain.currentFrame()];
    }

    VkDescriptorSet& Renderer::descriptorSet()
    {
        return m_descriptorSets[m_swapchain.currentFrame()];
    }

    Buffer& Renderer::uniformBuffer(Model& model)
    {
        return model.uniformBuffers[m_swapchain.currentFrame()];
    }


};
