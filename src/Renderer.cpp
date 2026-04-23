#include "Renderer.h"
#include "VulkanGlobals.h"

#include <stdexcept>
#include <array>
#include <chrono>
#include <cstring>
#include <cmath>
#include <fstream>
#include <algorithm>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

struct Vertex
{
    float pos[2];
    float color[3];
    float uv[2];

    static VkVertexInputBindingDescription getBindingDescription()
    {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(Vertex);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return bindingDescription;
    }

    static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions()
    {
        std::array<VkVertexInputAttributeDescription, 3> attributes{};

        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = VK_FORMAT_R32G32_SFLOAT;
        attributes[0].offset = offsetof(Vertex, pos);

        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributes[1].offset = offsetof(Vertex, color);

        attributes[2].binding = 0;
        attributes[2].location = 2;
        attributes[2].format = VK_FORMAT_R32G32_SFLOAT;
        attributes[2].offset = offsetof(Vertex, uv);

        return attributes;
    }
};

struct UniformBufferObject
{
    float time = 0.0f;
    float padding[3] = {};
};

struct PushConstantData
{
    float scale = 1.0f;
};

const std::vector<Vertex> g_Vertices =
{
    { { 0.0f, -0.5f }, {1,0,0}, {0.5f, 1.0f} },
    { { 0.5f,  0.5f }, {0,1,0}, {1.0f, 0.0f} },
    { {-0.5f,  0.5f }, {0,0,1}, {0.0f, 0.0f} }
};

// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------
Renderer::Renderer(Window& window,
    Instance& instance,
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkSurfaceKHR surface)
    : m_Window(window),
    m_Instance(instance),
    m_PhysicalDevice(physicalDevice),
    m_LogicalDevice(logicalDevice),
    m_Surface(surface),
    m_SwapChain(physicalDevice, logicalDevice, surface,
        window.width(), window.height())
{
    createCommandPool();
    createDepthResources();

    m_Pipeline = Pipeline(
        m_LogicalDevice,
        m_SwapChain,
        "shaders/vert.spv",
        "shaders/frag.spv"
    );

    createFramebuffers();

    m_Texture = std::make_unique<Texture>(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandPool,
        "textures/texture.jpg"
    );

    createVertexBuffer();
    createUniformBuffers();
    
    m_DescriptorManager = DescriptorManager(
        m_LogicalDevice,
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        *m_Texture,
        MAX_FRAMES_IN_FLIGHT
    );

    createCommandBuffers();
    m_SyncObjects = SyncObjects(m_LogicalDevice, MAX_FRAMES_IN_FLIGHT);
}

// ------------------------------------------------------------
// Frame rendering
// ------------------------------------------------------------
void Renderer::drawFrame()
{
    VkFence inFlightFence = m_SyncObjects.inFlightFence(m_CurrentFrame);

    vkWaitForFences(m_LogicalDevice.handle(), 1, &inFlightFence, VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    VkResult result = vkAcquireNextImageKHR(
        m_LogicalDevice.handle(),
        m_SwapChain.handle(),
        UINT64_MAX,
        m_SyncObjects.imageAvailable(m_CurrentFrame),
        VK_NULL_HANDLE,
        &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR)
    {
        recreateSwapChain();
        return;
    }
    else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
    {
        throw std::runtime_error("failed to acquire swap chain image");
    }

    vkResetFences(m_LogicalDevice.handle(), 1,
        &inFlightFence);

    vkResetCommandBuffer(m_CommandBuffers[m_CurrentFrame], 0);

    updateUniformBuffer(static_cast<uint32_t>(m_CurrentFrame));
    recordCommandBuffer(m_CommandBuffers[m_CurrentFrame], imageIndex);

    VkSemaphore waitSemaphores[] = {
        m_SyncObjects.imageAvailable(m_CurrentFrame)
    };
    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    VkSemaphore signalSemaphores[] = {
        m_SyncObjects.renderFinished(m_CurrentFrame)
    };

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &m_CommandBuffers[m_CurrentFrame];
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(m_LogicalDevice.graphicsQueue(),
        1, &submitInfo,
        inFlightFence) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to submit draw command buffer");
    }

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = { m_SwapChain.handle() };
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(m_LogicalDevice.presentQueue(), &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR ||
        result == VK_SUBOPTIMAL_KHR)
    {
        recreateSwapChain();
    }
    else if (result != VK_SUCCESS)
    {
        throw std::runtime_error("failed to present swap chain image");
    }

    m_Pipeline.recreate(
        m_SwapChain,
        "shaders/vert.spv",
        "shaders/frag.spv"
    );

    m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

// ------------------------------------------------------------
// Swapchain recreation
// ------------------------------------------------------------
void Renderer::recreateSwapChain()
{
    int width = 0, height = 0;
    glfwGetFramebufferSize(m_Window.handle(), &width, &height);

    while (width == 0 || height == 0)
    {
        glfwGetFramebufferSize(m_Window.handle(), &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(m_LogicalDevice.handle());

    cleanupSwapChain();

    m_SwapChain.recreate(width, height);
    
    createDepthResources();
    createFramebuffers();

    m_DescriptorManager.recreate(
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        *m_Texture,
        MAX_FRAMES_IN_FLIGHT
    );
}

// ------------------------------------------------------------
// Cleanup
// ------------------------------------------------------------
void Renderer::cleanup()
{
    m_DescriptorManager = DescriptorManager{};

    vkDeviceWaitIdle(m_LogicalDevice.handle());

    cleanupSwapChain();

    m_Texture.reset();

    m_UniformBuffers.clear();
    m_VertexBuffer = Buffer{};
    
    m_SyncObjects = SyncObjects{};

    if (m_CommandPool != VK_NULL_HANDLE)
        vkDestroyCommandPool(m_LogicalDevice.handle(), m_CommandPool, nullptr);
}

// ------------------------------------------------------------
// Swapchain cleanup
// ------------------------------------------------------------
void Renderer::cleanupSwapChain()
{
    for (auto fb : m_SwapChainFramebuffers)
    {
        if (fb != VK_NULL_HANDLE)
            vkDestroyFramebuffer(m_LogicalDevice.handle(), fb, nullptr);
    }
    m_SwapChainFramebuffers.clear();

    // depth cleanup
    m_DepthImage.reset();
}

void Renderer::createFramebuffers()
{
    m_SwapChainFramebuffers.resize(m_SwapChain.imageViews().size());

    for (size_t i = 0; i < m_SwapChain.imageViews().size(); i++)
    {
        std::array<VkImageView, 2> attachments =
        {
            m_SwapChain.imageViews()[i],
            m_DepthImage->view()
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = m_Pipeline.renderPass();
        framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = m_SwapChain.extent().width;
        framebufferInfo.height = m_SwapChain.extent().height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(m_LogicalDevice.handle(), &framebufferInfo, nullptr, &m_SwapChainFramebuffers[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create framebuffer!");
        }
    }
}

void Renderer::createDepthResources()
{
    VkFormat depthFormat = findDepthFormat();

    m_DepthImage = std::make_unique<Image>(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandPool,
        m_SwapChain.extent().width,
        m_SwapChain.extent().height,
        depthFormat,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        VK_IMAGE_ASPECT_DEPTH_BIT,
        1
    );

    m_DepthImage->transitionLayout(
        depthFormat,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        1
    );
}
void Renderer::createCommandPool()
{
    QueueFamilyIndices queueFamilyIndices = m_PhysicalDevice.queueFamilies();

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

    if (vkCreateCommandPool(m_LogicalDevice.handle(), &poolInfo, nullptr, &m_CommandPool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create command pool!");
    }
}

void Renderer::createCommandBuffers()
{
    m_CommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_CommandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = static_cast<uint32_t>(m_CommandBuffers.size());

    if (vkAllocateCommandBuffers(m_LogicalDevice.handle(), &allocInfo, m_CommandBuffers.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate command buffers!");
    }
}

void Renderer::createVertexBuffer()
{
    VkDeviceSize bufferSize = sizeof(g_Vertices[0]) * g_Vertices.size();

    m_VertexBuffer = Buffer(
        m_PhysicalDevice,
        m_LogicalDevice,
        bufferSize,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    m_VertexBuffer.write(g_Vertices.data(), bufferSize);
}

void Renderer::createUniformBuffers()
{
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);

    m_UniformBuffers.clear();
    m_UniformBuffers.reserve(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        Buffer buffer(
            m_PhysicalDevice,
            m_LogicalDevice,
            bufferSize,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

        buffer.map();
        m_UniformBuffers.push_back(std::move(buffer));
    }
}

VkCommandBuffer Renderer::beginSingleTimeCommands()
{
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_CommandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer{};
    vkAllocateCommandBuffers(m_LogicalDevice.handle(), &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    return commandBuffer;
}

void Renderer::endSingleTimeCommands(VkCommandBuffer commandBuffer)
{
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(m_LogicalDevice.graphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_LogicalDevice.graphicsQueue());

    vkFreeCommandBuffers(m_LogicalDevice.handle(), m_CommandPool, 1, &commandBuffer);
}


VkFormat Renderer::findSupportedFormat(const std::vector<VkFormat>& candidates,
    VkImageTiling tiling,
    VkFormatFeatureFlags features)
{
    for (VkFormat format : candidates)
    {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(m_PhysicalDevice.handle(), format, &props);

        if (tiling == VK_IMAGE_TILING_LINEAR &&
            (props.linearTilingFeatures & features) == features)
        {
            return format;
        }

        if (tiling == VK_IMAGE_TILING_OPTIMAL &&
            (props.optimalTilingFeatures & features) == features)
        {
            return format;
        }
    }

    throw std::runtime_error("failed to find supported format!");
}

VkFormat Renderer::findDepthFormat()
{
    return findSupportedFormat(
        {
            VK_FORMAT_D32_SFLOAT,
            VK_FORMAT_D32_SFLOAT_S8_UINT,
            VK_FORMAT_D24_UNORM_S8_UINT
        },
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

void Renderer::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex)
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to begin recording command buffer!");
    }

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_Pipeline.renderPass();
    renderPassInfo.framebuffer = m_SwapChainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = { 0, 0 };
    renderPassInfo.renderArea.extent = m_SwapChain.extent();

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = { {0.0f, 0.0f, 0.0f, 1.0f} };
    clearValues[1].depthStencil = { 1.0f, 0 };

    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline.handle());

    VkBuffer vertexBuffers[] = { m_VertexBuffer.handle() };
    VkDeviceSize offsets[] = { 0 };

    vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
    VkDescriptorSet descriptorSet =
        m_DescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_Pipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    PushConstantData pushData{};
    pushData.scale = 1.0f + 0.25f * std::sin(static_cast<float>(glfwGetTime()));

    vkCmdPushConstants(
        commandBuffer,
        m_Pipeline.layout(),
        VK_SHADER_STAGE_VERTEX_BIT,
        0,
        sizeof(PushConstantData),
        &pushData);

    vkCmdDraw(
        commandBuffer,
        static_cast<uint32_t>(g_Vertices.size()),
        1,
        0,
        0);

    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer!");
    }
}

void Renderer::updateUniformBuffer(uint32_t currentImage)
{
    static auto startTime = std::chrono::high_resolution_clock::now();

    auto currentTime = std::chrono::high_resolution_clock::now();
    float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

    UniformBufferObject ubo{};
    ubo.time = time;

    m_UniformBuffers[currentImage].write(&ubo, sizeof(ubo));
}