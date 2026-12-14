#include "swapchain.hpp"


namespace Render
{
    Swapchain::Swapchain()
    {}

    void Swapchain::init(GraphicalDevice* device)
    {
        p_device = device;
        createSwapchain();
        createImages();
        createRenderPass();
        createDepthResources();
        createFramebuffers();
        createSyncObjects();
    }

    void Swapchain::refresh()
    {
        destroyResources();
        createSwapchain();
        createImages();
        createRenderPass();
        createDepthResources();
        createFramebuffers();
        createSyncObjects();
    }

    void Swapchain::destroyResources()
    {
        for (VkFramebuffer framebuffer : m_framebuffers) {
            vkDestroyFramebuffer(p_device->logical(), framebuffer, nullptr);
        }
        vkDestroyRenderPass(p_device->logical(), m_renderPass, nullptr);

        for (size_t i=0; i < m_imageCount; i++) {
            p_device->imageman().destroyImage(m_images[i]);
            p_device->imageman().destroyImage(m_depthImages[i]);
        }

        for (size_t i=0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            vkDestroySemaphore(p_device->logical(), m_renderSemaphores[i], nullptr);
            vkDestroySemaphore(p_device->logical(), m_imageSemaphores[i], nullptr);
            vkDestroyFence(p_device->logical(), m_inFlightFences[i], nullptr);
        }
    }

    void Swapchain::destroy()
    {
        destroyResources();
        vkDestroySwapchainKHR(p_device->logical(), m_swapchain, nullptr);
    }

    void Swapchain::createSwapchain()
    {
        VkSurfaceFormatKHR surfaceFormat = p_device->surfaceFormat();
        m_imageFormat = surfaceFormat.format;

        VkPresentModeKHR presentMode = p_device->presentMode();

        VkSurfaceCapabilitiesKHR surfaceCapabilities = p_device->swapchainSupport().capabilities;

        m_imageCount = surfaceCapabilities.minImageCount + 1;
        if (surfaceCapabilities.maxImageCount > 0
         && surfaceCapabilities.maxImageCount < m_imageCount) {
            m_imageCount = surfaceCapabilities.maxImageCount;
        }

        VkSwapchainCreateInfoKHR createInfo {
            .sType                 = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface               = p_device->surface(),
            .minImageCount         = m_imageCount,
            .imageFormat           = surfaceFormat.format,
            .imageColorSpace       = surfaceFormat.colorSpace,
            .imageExtent           = p_device->extent(),
            .imageArrayLayers      = 1,
            .imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .preTransform          = surfaceCapabilities.currentTransform,
            .compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode           = presentMode,
            .clipped               = VK_TRUE,
            .oldSwapchain          = m_swapchain
        };

        uint32_t queueFamilyIndices[] = {
            p_device->queueFamilyIndices().graphicsFamily.value(),
            p_device->queueFamilyIndices().presentFamily.value()
        };

        if (p_device->queueFamilyIndices().graphicsFamily !=
            p_device->queueFamilyIndices().presentFamily) {
            createInfo.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices   = queueFamilyIndices;
        }
        else {
            createInfo.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
        }

        VkSwapchainKHR replacement = VK_NULL_HANDLE;
        const VkResult result = vkCreateSwapchainKHR(p_device->logical(), &createInfo, nullptr, &replacement);
        if (result != VK_SUCCESS) {
            throw std::runtime_error(fmt::format("failed to create swapchain ({})", static_cast<int>(result)));
        }
        if (m_swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(p_device->logical(), m_swapchain, nullptr);
        }
        m_swapchain = replacement;
    }

    void Swapchain::createImages()
    {
        vkGetSwapchainImagesKHR(p_device->logical(), m_swapchain, &m_imageCount, nullptr);
        m_images.resize(m_imageCount);

        std::vector<VkImage> images(m_imageCount);
        vkGetSwapchainImagesKHR(p_device->logical(), m_swapchain, &m_imageCount, images.data());

        for (uint32_t i=0; i<m_imageCount; i++) {
            m_images[i].image = images[i];
            p_device->imageman().createView(m_images[i], m_imageFormat, VK_IMAGE_ASPECT_COLOR_BIT);
        }
    }

    VkResult Swapchain::createRenderPass()
    {
        m_depthFormat = p_device->findSupportedFormat(
            { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT },
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
        );

        VkAttachmentDescription colorAttachment {
            .format = m_imageFormat,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
        };

        VkAttachmentDescription depthAttachment {
            .format = m_depthFormat,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        };

        VkAttachmentReference colorAttachmentRef{
            .attachment = 0,
            .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
        };

        VkAttachmentReference depthAttachmentRef{
            .attachment = 1,
            .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        };

        VkSubpassDescription subpass {
            .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorAttachmentRef,
            .pDepthStencilAttachment = &depthAttachmentRef,
        };

        VkSubpassDependency dependency {
            .srcSubpass    = VK_SUBPASS_EXTERNAL,
            .dstSubpass    = 0,
            .srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                           | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            .dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                           | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
                           | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
        };


        std::array<VkAttachmentDescription, 2> attachments = {colorAttachment, depthAttachment};

        VkRenderPassCreateInfo renderPassInfo {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .attachmentCount = static_cast<uint32_t>(attachments.size()),
            .pAttachments = attachments.data(),
            .subpassCount = 1,
            .pSubpasses = &subpass,
            .dependencyCount = 1,
            .pDependencies = &dependency
        };

        return vkCreateRenderPass(p_device->logical(), &renderPassInfo, nullptr, &m_renderPass);

    }

    void Swapchain::createDepthResources()
    {
        m_depthImages.resize(m_imageCount);
        for (size_t i=0; i<m_imageCount; i++) {
            p_device->imageman().createImage(
                m_depthImages[i], p_device->extent().width, p_device->extent().height, m_depthFormat,
                VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
            p_device->imageman().allocateMemory(
                m_depthImages[i], VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            p_device->imageman().createView(
                m_depthImages[i], m_depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
        }
    }

    VkResult Swapchain::createFramebuffers()
    {
        m_framebuffers.resize(m_imageCount);
        VkResult result;
        for (uint32_t i = 0; i < m_imageCount; i++) {
            std::array<VkImageView, 2> attachments = {m_images[i].view, m_depthImages[i].view};

            VkFramebufferCreateInfo framebufferInfo {
                .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .renderPass = m_renderPass,
                .attachmentCount = static_cast<uint32_t>(attachments.size()),
                .pAttachments = attachments.data(),
                .width = p_device->extent().width,
                .height = p_device->extent().height,
                .layers = 1
            };

            result = vkCreateFramebuffer(
                p_device->logical(), &framebufferInfo, nullptr, &m_framebuffers[i]
            );
            if (result != VK_SUCCESS)
                return result;
        }
        return result;
    }

    void Swapchain::createSyncObjects()
    {
        m_imageSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
        m_renderSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
        m_inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

        VkSemaphoreCreateInfo semaphoreInfo{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };

        VkFenceCreateInfo fenceInfo{
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };

        VkResult result;
        for (uint8_t i=0; i<MAX_FRAMES_IN_FLIGHT; i++) {
            result = vkCreateSemaphore(
                p_device->logical(), &semaphoreInfo, nullptr, &m_imageSemaphores[i]
            );
            if (result != VK_SUCCESS) {
                throw std::runtime_error("failed to create image available semaphore");
            }
            result = vkCreateSemaphore(
                p_device->logical(), &semaphoreInfo, nullptr, &m_renderSemaphores[i]
            );
            if (result != VK_SUCCESS) {
                throw std::runtime_error("failed to create render finished semaphore");
            }
            result = vkCreateFence(
                p_device->logical(), &fenceInfo, nullptr, &m_inFlightFences[i]
            );
            if (result != VK_SUCCESS) {
                throw std::runtime_error("failed to create image available semaphore");
            }
        }

    }

    VkRenderPass Swapchain::renderPass()
    {
        return m_renderPass;
    }

    VkResult Swapchain::nextImage(uint32_t& imageIndex)
    {
        vkWaitForFences(p_device->logical(), 1, &m_inFlightFences[m_currentFrame], VK_TRUE, UINT64_MAX);
        return vkAcquireNextImageKHR(
            p_device->logical(), m_swapchain, UINT64_MAX,
            m_imageSemaphores[m_currentFrame], VK_NULL_HANDLE, &imageIndex
        );
    }

    void Swapchain::resetFences()
    {
        vkResetFences(p_device->logical(), 1, &m_inFlightFences[m_currentFrame]);
    }

    void Swapchain::incrementFrame()
    {
        m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
    }

    const VkSwapchainKHR& Swapchain::swapchain()
    {
        return m_swapchain;
    }

    VkSemaphore& Swapchain::imageSemaphore()
    {
        return m_imageSemaphores[m_currentFrame];
    }

    VkSemaphore& Swapchain::renderSemaphore()
    {
        return m_renderSemaphores[m_currentFrame];
    }

    VkFence&     Swapchain::inFlightFence()
    {
        return m_inFlightFences[m_currentFrame];
    }

    const uint32_t Swapchain::currentFrame()
    {
        return m_currentFrame;
    }

    const VkFramebuffer& Swapchain::framebuffer(uint32_t index)
    {
        return m_framebuffers[index];
    }
};
