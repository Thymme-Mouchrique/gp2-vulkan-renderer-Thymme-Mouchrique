#include "Renderer.h"
#include "VulkanGlobals.h"

#include <stdexcept>
#include <array>
#include <chrono>
#include <cstring>
#include <cmath>
#include <fstream>
#include <algorithm>
#include "Vertex.h"
#include <iostream>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct UniformBufferObject
{
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};

struct PushConstantData
{
    float scale = 1.0f;
    int textureIndex = 0;
};
//
//const std::vector<Vertex> g_Vertices =
//{
//    { { 0.0f, -0.5f }, {1,0,0}, {0.5f, 1.0f} },
//    { { 0.5f,  0.5f }, {0,1,0}, {1.0f, 0.0f} },
//    { {-0.5f,  0.5f }, {0,0,1}, {0.0f, 0.0f} }
//};
//
//const std::vector<uint32_t> g_Indices =
//{
//    0, 1, 2
//};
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
    m_CommandSystem = CommandSystem(
        m_LogicalDevice,
        m_PhysicalDevice,
        MAX_FRAMES_IN_FLIGHT
    );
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
        m_CommandSystem.pool(),
        "textures/texture.jpg"
    );

    m_Model = Model(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandSystem.pool(),
        "assets/Sponza/glTF/Sponza.gltf"
    );

    m_TextureRefs = m_Model.textureRefs();

    //TODO: these values should be based on the camera object because now you have to set them twice (in the swapchain too)
    m_Camera.setPosition({ 10.0f, 1.5f, 0.f });
    m_Camera.setRotation(0.0f, -glm::pi<float>());
    m_Camera.setPerspective(
        glm::radians(60.f),
        static_cast<float>(m_SwapChain.extent().width) / m_SwapChain.extent().height,
        0.1f,
        10000.0f
    );

    createUniformBuffers();
    
    m_DescriptorManager = DescriptorManager(
        m_LogicalDevice,
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        m_TextureRefs,
        MAX_FRAMES_IN_FLIGHT
    );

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

    VkCommandBuffer commandBuffer = m_CommandSystem.buffer(m_CurrentFrame);
    vkResetCommandBuffer(commandBuffer, 0);

    float currentTime = static_cast<float>(glfwGetTime());
    float deltaTime = currentTime - m_LastFrameTime;
    m_LastFrameTime = currentTime;

    updateMouseLook();
    updateCamera(deltaTime);
   
    updateUniformBuffer(static_cast<uint32_t>(m_CurrentFrame));
    recordCommandBuffer(commandBuffer, imageIndex);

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
    submitInfo.pCommandBuffers = &commandBuffer;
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

    m_Camera.setPerspective(
        glm::radians(60.f),
        static_cast<float>(m_SwapChain.extent().width) / m_SwapChain.extent().height,
        0.1f,
        10000.0f
    );

    createDepthResources();

    m_Pipeline.recreate(
        m_SwapChain,
        "shaders/vert.spv",
        "shaders/frag.spv"
    );

    createFramebuffers();

    m_DescriptorManager.recreate(
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        m_TextureRefs,
        MAX_FRAMES_IN_FLIGHT
    );
}

// camera mov
void Renderer::updateCamera(float deltaTime)
{
    const float speed = 5.f;

    glm::vec3 position = m_Camera.position();

    float yaw = m_Camera.yaw();

    glm::vec3 forward{
        std::cos(yaw),
        0.0f,
        std::sin(yaw)
    };

    glm::vec3 right{
        -forward.z,
        0.0f,
        forward.x
    };

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_W) == GLFW_PRESS)
        position += forward * speed * deltaTime;

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_S) == GLFW_PRESS)
        position -= forward * speed * deltaTime;

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_D) == GLFW_PRESS)
        position += right * speed * deltaTime;

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_A) == GLFW_PRESS)
        position -= right * speed * deltaTime;
    if (glfwGetKey(m_Window.handle(), GLFW_KEY_E) == GLFW_PRESS)
        position.y += speed * deltaTime;

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_Q) == GLFW_PRESS)
        position.y -= speed * deltaTime;

    m_Camera.setPosition(position);
}
void Renderer::updateMouseLook()
{
    double mouseX, mouseY;
    glfwGetCursorPos(m_Window.handle(), &mouseX, &mouseY);

    if (m_FirstMouse)
    {
        m_LastMouseX = mouseX;
        m_LastMouseY = mouseY;
        m_FirstMouse = false;
    }

    float offsetX = static_cast<float>(mouseX - m_LastMouseX);
    float offsetY = static_cast<float>(m_LastMouseY - mouseY);

    m_LastMouseX = mouseX;
    m_LastMouseY = mouseY;

    const float sensitivity = 0.0025f;

    float yaw = m_Camera.yaw();
    float pitch = m_Camera.pitch();

    yaw += offsetX * sensitivity;
    pitch += offsetY * sensitivity;

    const float limit = 1.55f;

    if (pitch > limit) pitch = limit;
    if (pitch < -limit) pitch = -limit;

    m_Camera.setRotation(pitch, yaw);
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

	m_Model = Model{};

    m_SyncObjects = SyncObjects{};

    m_CommandSystem = CommandSystem{};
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
        m_CommandSystem.pool(),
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

    m_Model.draw(commandBuffer, m_Pipeline.layout());
    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer!");
    }
}

void Renderer::updateUniformBuffer(uint32_t currentImage)
{
    UniformBufferObject ubo{};

    ubo.model = glm::mat4(1.0f);
    ubo.view = m_Camera.view();
    ubo.proj = m_Camera.projection();

    m_UniformBuffers[currentImage].write(&ubo, sizeof(ubo));
}