#include "Renderer.h"
#include "VulkanGlobals.h"

#include <stdexcept>
#include <array>
#include <chrono>
#include <cstring>
#include <cmath>
#include <fstream>
#include <algorithm>
#include <iostream>

#include "Vertex.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

struct UniformBufferObject
{
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};

struct ToneMappingPushConstants
{
    float exposure;
};
struct PushConstantData
{
    float scale = 1.0f;

    int albedoTextureIndex = 0;
    int metallicRoughnessTextureIndex = 0;
    int normalTextureIndex = 0;

    float metallicFactor = 1.0f;
    float roughnessFactor = 1.0f;

    int hasMetallicRoughnessTexture = 0;
    int hasNormalTexture = 0;

    int alphaMasked = 0;
    float alphaCutoff = 0.5f;
};

Renderer::Renderer(
    Window& window,
    Instance& instance,
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkSurfaceKHR surface)
    : m_Window(window),
    m_Instance(instance),
    m_PhysicalDevice(physicalDevice),
    m_LogicalDevice(logicalDevice),
    m_Surface(surface),
    m_SwapChain(physicalDevice, logicalDevice, surface, window.width(), window.height())
{
    m_CommandSystem = CommandSystem(
        m_LogicalDevice,
        m_PhysicalDevice,
        MAX_FRAMES_IN_FLIGHT);

    m_Allocator = VulkanAllocator(
        m_Instance.handle(),
        m_PhysicalDevice,
        m_LogicalDevice);

    createDepthResources();
    createGBufferResources();

    m_Pipeline = Pipeline(
        m_LogicalDevice,
        m_SwapChain,
        std::string(SHADER_DIR) + "/vert.spv",
        std::string(SHADER_DIR) + "/frag.spv");

    m_DepthPrepassPipeline = DepthPrepassPipeline(
        m_LogicalDevice,
        m_SwapChain,
        m_Pipeline.descriptorSetLayout(),
        std::string(SHADER_DIR) + "/depth_prepass.vert.spv",
        std::string(SHADER_DIR) + "/depth_prepass.frag.spv");

    m_LightingPipeline = LightingPipeline(
        m_LogicalDevice,
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/lighting.frag.spv");

    m_ToneMappingPipeline = ToneMappingPipeline(
        m_LogicalDevice,
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/tonemap.frag.spv");

    m_Texture = std::make_unique<Texture>(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandSystem,
        m_Allocator,
        std::string(TEXTURE_DIR) + "/texture.jpg");

    m_Models.emplace_back(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandSystem,
        m_Allocator,
        std::string(ASSET_DIR) + "/Sponza/glTF/Sponza.gltf");
    //std::string(ASSET_DIR) + "/3DProj/1GD29_Mouchrique_Thymme_Retake.gltf");

    m_TextureRefs.clear();

    for (const Model& model : m_Models)
    {
        const auto& refs = model.textureRefs();

        m_TextureRefs.insert(
            m_TextureRefs.end(),
            refs.begin(),
            refs.end());
    }

    std::cout << "Raw texture refs: "
        << m_TextureRefs.size()
        << std::endl;

    std::vector<Texture*> uniqueTextureRefs;
    uniqueTextureRefs.reserve(m_TextureRefs.size());

    for (Texture* texture : m_TextureRefs)
    {
        if (texture == nullptr)
        {
            continue;
        }

        const bool alreadyAdded =
            std::find(
                uniqueTextureRefs.begin(),
                uniqueTextureRefs.end(),
                texture) != uniqueTextureRefs.end();

        if (!alreadyAdded)
        {
            uniqueTextureRefs.push_back(texture);
        }
    }

    m_TextureRefs = std::move(uniqueTextureRefs);

    std::cout << "Unique texture refs: "
        << m_TextureRefs.size()
        << std::endl;

    if (m_TextureRefs.size() > DescriptorManager::MAX_TEXTURES)
    {
        throw std::runtime_error("too many textures for descriptor array");
    }

    m_Camera.setPosition({ 10.0f, 1.5f, 0.0f });
    m_Camera.setRotation(0.0f, -glm::pi<float>());

    updateProjection();

    createUniformBuffers();

    m_LightingSystem.createBuffers(
        m_Allocator,
        MAX_FRAMES_IN_FLIGHT);

    m_DescriptorManager = DescriptorManager(
        m_LogicalDevice,
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        m_TextureRefs,
        MAX_FRAMES_IN_FLIGHT);

    m_CubeMapPipeline = CubeMapPipeline(
        m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/equirect_to_cubemap.frag.spv");

    m_IrradiancePipeline = CubeMapPipeline(
        m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/irradiance_convolution.frag.spv");

    createIBLResources();

    m_CubeMapDescriptorManager = CubeMapDescriptorManager(
        m_LogicalDevice,
        m_CubeMapPipeline.descriptorSetLayout(),
        m_EnvironmentHDR->image());

    renderEquirectangularToCubeMap();

    m_IrradianceDescriptorManager = CubeMapDescriptorManager(
        m_LogicalDevice,
        m_IrradiancePipeline.descriptorSetLayout(),
        *m_EnvironmentCubeMap);

    renderIrradianceMap();

    m_LightingDescriptorManager = LightingDescriptorManager(
        m_LogicalDevice,
        m_LightingPipeline.descriptorSetLayout(),
        *m_GBufferAlbedo,
        *m_GBufferNormal,
        *m_GBufferMaterial,
        *m_GBufferPosition,
        *m_EnvironmentCubeMap,
		*m_IrradianceMap,
        m_LightingSystem.lightBuffers(),
        m_LightingSystem.cameraBuffers(),
        MAX_FRAMES_IN_FLIGHT);

    m_ToneMappingDescriptorManager = ToneMappingDescriptorManager(
        m_LogicalDevice,
        m_ToneMappingPipeline.descriptorSetLayout(),
        *m_HDRColor,
        MAX_FRAMES_IN_FLIGHT);

    m_SyncObjects = SyncObjects(
        m_LogicalDevice,
        MAX_FRAMES_IN_FLIGHT,
        m_SwapChain.imageCount());
}

void Renderer::drawFrame()
{
    int framebufferWidth = 0;
    int framebufferHeight = 0;

    glfwGetFramebufferSize(
        m_Window.handle(),
        &framebufferWidth,
        &framebufferHeight);

    if (framebufferWidth == 0 || framebufferHeight == 0)
    {
        return;
    }

    if (static_cast<uint32_t>(framebufferWidth) != m_SwapChain.extent().width ||
        static_cast<uint32_t>(framebufferHeight) != m_SwapChain.extent().height)
    {
        recreateSwapChain();
        return;
    }

    float scroll = m_Window.consumeScrollOffsetY();

    if (scroll != 0.0f)
    {
        m_Camera.updateScroll(scroll);
        updateProjection();
    }

    VkFence inFlightFence = m_SyncObjects.inFlightFence(m_CurrentFrame);

    vkWaitForFences(
        m_LogicalDevice.handle(),
        1,
        &inFlightFence,
        VK_TRUE,
        UINT64_MAX);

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

    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
    {
        throw std::runtime_error("failed to acquire swap chain image");
    }

    vkResetFences(
        m_LogicalDevice.handle(),
        1,
        &inFlightFence);

    VkCommandBuffer commandBuffer = m_CommandSystem.buffer(m_CurrentFrame);

    vkResetCommandBuffer(commandBuffer, 0);

    float currentTime = static_cast<float>(glfwGetTime());
    float deltaTime = currentTime - m_LastFrameTime;
    m_LastFrameTime = currentTime;

    m_Camera.updateMouseLook(m_Window);
    m_Camera.updateMovement(m_Window, deltaTime);

    updateUniformBuffer(static_cast<uint32_t>(m_CurrentFrame));

    m_LightingSystem.update(static_cast<uint32_t>(m_CurrentFrame), m_Camera);

    recordCommandBuffer(commandBuffer, imageIndex);

    VkSemaphoreSubmitInfo waitSemaphoreInfo{};
    waitSemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    waitSemaphoreInfo.semaphore = m_SyncObjects.imageAvailable(m_CurrentFrame);
    waitSemaphoreInfo.value = 0;
    waitSemaphoreInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    waitSemaphoreInfo.deviceIndex = 0;

    VkCommandBufferSubmitInfo commandBufferInfo{};
    commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commandBufferInfo.commandBuffer = commandBuffer;
    commandBufferInfo.deviceMask = 1;

    VkSemaphoreSubmitInfo signalSemaphoreInfo{};
    signalSemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signalSemaphoreInfo.semaphore = m_SyncObjects.renderFinished(imageIndex);
    signalSemaphoreInfo.value = 0;
    signalSemaphoreInfo.stageMask = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    signalSemaphoreInfo.deviceIndex = 0;

    VkSubmitInfo2 submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submitInfo.waitSemaphoreInfoCount = 1;
    submitInfo.pWaitSemaphoreInfos = &waitSemaphoreInfo;
    submitInfo.commandBufferInfoCount = 1;
    submitInfo.pCommandBufferInfos = &commandBufferInfo;
    submitInfo.signalSemaphoreInfoCount = 1;
    submitInfo.pSignalSemaphoreInfos = &signalSemaphoreInfo;

    if (vkQueueSubmit2(
        m_LogicalDevice.graphicsQueue(),
        1,
        &submitInfo,
        inFlightFence) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to submit draw command buffer");
    }

    VkSemaphore presentWaitSemaphores[] =
    {
        m_SyncObjects.renderFinished(imageIndex)
    };

    VkSwapchainKHR swapChains[] =
    {
        m_SwapChain.handle()
    };

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = presentWaitSemaphores;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(
        m_LogicalDevice.presentQueue(),
        &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
    {
        recreateSwapChain();
    }
    else if (result != VK_SUCCESS)
    {
        throw std::runtime_error("failed to present swap chain image");
    }

    m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Renderer::recreateSwapChain()
{
    int width = 0;
    int height = 0;

    glfwGetFramebufferSize(m_Window.handle(), &width, &height);

    while (width == 0 || height == 0)
    {
        glfwGetFramebufferSize(m_Window.handle(), &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(m_LogicalDevice.handle());

    m_ToneMappingDescriptorManager = ToneMappingDescriptorManager{};
    m_LightingDescriptorManager = LightingDescriptorManager{};
    m_DescriptorManager = DescriptorManager{};


    cleanupSwapChain();
    m_CurrentFrame = 0;

    m_SwapChain.recreate(width, height);
    updateProjection();

    createDepthResources();
    createGBufferResources();

    m_Pipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/vert.spv",
        std::string(SHADER_DIR) + "/frag.spv");

    m_DepthPrepassPipeline.recreate(m_SwapChain, 
        std::string(SHADER_DIR) + "/depth_prepass.vert.spv", 
        std::string(SHADER_DIR) + "/depth_prepass.frag.spv");

    m_LightingPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/lighting.frag.spv");

    m_ToneMappingPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/tonemap.frag.spv");

    m_CubeMapPipeline = CubeMapPipeline(
        m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/equirect_to_cubemap.frag.spv");

    m_DescriptorManager = DescriptorManager(
        m_LogicalDevice,
        m_Pipeline.descriptorSetLayout(),
        m_UniformBuffers,
        m_TextureRefs,
        MAX_FRAMES_IN_FLIGHT);

    m_LightingDescriptorManager = LightingDescriptorManager(
        m_LogicalDevice,
        m_LightingPipeline.descriptorSetLayout(),
        *m_GBufferAlbedo,
        *m_GBufferNormal,
        *m_GBufferMaterial,
        *m_GBufferPosition,
        *m_EnvironmentCubeMap,
        *m_IrradianceMap,
        m_LightingSystem.lightBuffers(),
        m_LightingSystem.cameraBuffers(),
        MAX_FRAMES_IN_FLIGHT);

    m_ToneMappingDescriptorManager = ToneMappingDescriptorManager(
        m_LogicalDevice,
        m_ToneMappingPipeline.descriptorSetLayout(),
        *m_HDRColor,
        MAX_FRAMES_IN_FLIGHT);

    m_SyncObjects = SyncObjects(
        m_LogicalDevice,
        MAX_FRAMES_IN_FLIGHT,
        m_SwapChain.imageCount());
}

float Renderer::CalculateExposure(float aperture,float shutterSpeed, float iso)
{
    const float ev100 = std::log2((aperture * aperture) / shutterSpeed * 100.0f / iso);

    return 1.0f / (1.2f * std::pow(2.0f, ev100));
}

void Renderer::updateProjection()
{
    m_Camera.updateProjection(
        static_cast<float>(m_SwapChain.extent().width) /
        static_cast<float>(m_SwapChain.extent().height));
}

void Renderer::cleanup()
{
    vkDeviceWaitIdle(m_LogicalDevice.handle());

    m_ToneMappingDescriptorManager = ToneMappingDescriptorManager{};
    m_LightingDescriptorManager = LightingDescriptorManager{};
    m_DescriptorManager = DescriptorManager{};

	m_EnvironmentCubeMap.reset();
    m_EnvironmentHDR.reset();

    m_IrradianceDescriptorManager = CubeMapDescriptorManager{};
    m_CubeMapDescriptorManager = CubeMapDescriptorManager{};

    m_IrradiancePipeline = CubeMapPipeline{};
    m_CubeMapPipeline = CubeMapPipeline{};

    m_IrradianceMap.reset();
    m_EnvironmentCubeMap.reset();
    m_EnvironmentHDR.reset();

    cleanupSwapChain();

    m_Texture.reset();

    m_TextureRefs.clear();

    m_Models.clear();

    m_LightingSystem.cleanup();
    m_UniformBuffers.clear();

    m_ToneMappingPipeline = ToneMappingPipeline{};
    m_LightingPipeline = LightingPipeline{};
    m_DepthPrepassPipeline = DepthPrepassPipeline{};
    m_Pipeline = Pipeline{};

    m_SyncObjects = SyncObjects{};

    m_CommandSystem = CommandSystem{};

    m_Allocator = VulkanAllocator{};
}

void Renderer::cleanupSwapChain()
{
    m_HDRColor.reset();

    m_GBufferPosition.reset();
    m_GBufferMaterial.reset();
    m_GBufferNormal.reset();
    m_GBufferAlbedo.reset();

    m_DepthImage.reset();
}

void Renderer::createDepthResources()
{
    VkFormat depthFormat = findDepthFormat();

    m_DepthImage = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        m_SwapChain.extent().width,
        m_SwapChain.extent().height,
        depthFormat,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_DEPTH_BIT,
        1);

    VkCommandBuffer commandBuffer = m_CommandSystem.beginSingleTime();

    m_DepthImage->transitionLayout(
        commandBuffer,
        depthFormat,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        1);

    m_CommandSystem.endSingleTime(commandBuffer);
}
void Renderer::createGBufferResources()
{
    const uint32_t width = m_SwapChain.extent().width;
    const uint32_t height = m_SwapChain.extent().height;

    m_GBufferAlbedo = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_GBufferNormal = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R16G16B16A16_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_GBufferMaterial = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_GBufferPosition = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R16G16B16A16_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_HDRColor = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    VkCommandBuffer commandBuffer =
        m_CommandSystem.beginSingleTime();

    transitionImage(
        commandBuffer,
        m_GBufferAlbedo->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferNormal->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferMaterial->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferPosition->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_HDRColor->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    m_CommandSystem.endSingleTime(commandBuffer);
}
void Renderer::transitionImage(
    VkCommandBuffer commandBuffer,
    VkImage image,
    VkImageAspectFlags aspectMask,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;

    barrier.subresourceRange.aspectMask = aspectMask;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.srcAccessMask = VK_ACCESS_2_NONE;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else
    {
        throw std::runtime_error("unsupported image transition");
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}


void Renderer::createUniformBuffers()
{
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);

    m_UniformBuffers.clear();
    m_UniformBuffers.reserve(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        Buffer buffer(
            m_Allocator,
            bufferSize,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT);

        buffer.map();

        m_UniformBuffers.push_back(std::move(buffer));
    }
}

void Renderer::createIBLResources()
{
    m_EnvironmentHDR = std::make_unique<Texture>(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandSystem,
        m_Allocator,
        std::string(TEXTURE_DIR) + "/hdr/circus_arena_4k.hdr");

    m_EnvironmentCubeMap = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        512,
        512,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT |
        VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1,
        6,
        VK_IMAGE_VIEW_TYPE_CUBE,
        VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);

    m_IrradianceMap = std::make_unique<Image>(
        m_Allocator,
        m_PhysicalDevice,
        m_LogicalDevice,
        64,
        64,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT |
        VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1,
        6,
        VK_IMAGE_VIEW_TYPE_CUBE,
        VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);
}

void Renderer::renderEquirectangularToCubeMap()
{
    VkCommandBuffer commandBuffer =
        m_CommandSystem.beginSingleTime();

    m_EnvironmentCubeMap->transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        1,
        6);

    for (uint32_t face = 0; face < 6; ++face)
    {
        VkImageView faceView =
            m_EnvironmentCubeMap->createLayerView(face);

        VkRenderingAttachmentInfo colorAttachment{};
        colorAttachment.sType =
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

        colorAttachment.imageView = faceView;
        colorAttachment.imageLayout =
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

        VkClearValue clearValue{};
        clearValue.color =
        {
            {0.0f, 0.0f, 0.0f, 1.0f}
        };

        colorAttachment.clearValue = clearValue;

        VkRenderingInfo renderingInfo{};
        renderingInfo.sType =
            VK_STRUCTURE_TYPE_RENDERING_INFO;

        renderingInfo.renderArea.offset = { 0, 0 };
        renderingInfo.renderArea.extent = { 512, 512 };

        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;

        vkCmdBeginRendering(
            commandBuffer,
            &renderingInfo);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = 512.0f;
        viewport.height = 512.0f;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        vkCmdSetViewport(
            commandBuffer,
            0,
            1,
            &viewport);

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = { 512, 512 };

        vkCmdSetScissor(
            commandBuffer,
            0,
            1,
            &scissor);

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_CubeMapPipeline.handle());

        VkDescriptorSet descriptorSet =
            m_CubeMapDescriptorManager.set();

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_CubeMapPipeline.layout(),
            0,
            1,
            &descriptorSet,
            0,
            nullptr);

        struct PushConstants
        {
            int faceIndex;
        };

        PushConstants push{};
        push.faceIndex = static_cast<int>(face);

        vkCmdPushConstants(
            commandBuffer,
            m_CubeMapPipeline.layout(),
            VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(PushConstants),
            &push);

        vkCmdDraw(commandBuffer, 3, 1, 0, 0);

        vkCmdEndRendering(commandBuffer);

        vkDestroyImageView(
            m_LogicalDevice.handle(),
            faceView,
            nullptr);
    }

    m_EnvironmentCubeMap->transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1,
        6);

    m_CommandSystem.endSingleTime(commandBuffer);

}

void Renderer::renderIrradianceMap()
{
    VkCommandBuffer commandBuffer =
        m_CommandSystem.beginSingleTime();

    m_IrradianceMap->transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        1,
        6);

    for (uint32_t face = 0; face < 6; ++face)
    {
        VkImageView faceView =
            m_IrradianceMap->createLayerView(face);

        VkRenderingAttachmentInfo colorAttachment{};
        colorAttachment.sType =
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colorAttachment.imageView = faceView;
        colorAttachment.imageLayout =
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color =
        {
            {0.0f, 0.0f, 0.0f, 1.0f}
        };

        VkRenderingInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea.offset = { 0, 0 };
        renderingInfo.renderArea.extent = { 64, 64 };
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;

        vkCmdBeginRendering(commandBuffer, &renderingInfo);

        VkViewport viewport{};
        viewport.width = 64.0f;
        viewport.height = 64.0f;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = { 64, 64 };

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_IrradiancePipeline.handle());

        VkDescriptorSet descriptorSet =
            m_IrradianceDescriptorManager.set();

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_IrradiancePipeline.layout(),
            0,
            1,
            &descriptorSet,
            0,
            nullptr);

        struct PushConstants
        {
            int faceIndex;
        };

        PushConstants push{};
        push.faceIndex = static_cast<int>(face);

        vkCmdPushConstants(
            commandBuffer,
            m_IrradiancePipeline.layout(),
            VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(PushConstants),
            &push);

        vkCmdDraw(commandBuffer, 3, 1, 0, 0);

        vkCmdEndRendering(commandBuffer);

        vkDestroyImageView(
            m_LogicalDevice.handle(),
            faceView,
            nullptr);
    }

    m_IrradianceMap->transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1,
        6);

    m_CommandSystem.endSingleTime(commandBuffer);
}


VkFormat Renderer::findSupportedFormat(
    const std::vector<VkFormat>& candidates,
    VkImageTiling tiling,
    VkFormatFeatureFlags features)
{
    for (VkFormat format : candidates)
    {
        VkFormatProperties props{};
        vkGetPhysicalDeviceFormatProperties(
            m_PhysicalDevice.handle(),
            format,
            &props);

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

    throw std::runtime_error("failed to find supported format");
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

void Renderer::recordCommandBuffer(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex)
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to begin recording command buffer");
    }

    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo depthPrepassAttachment{};
    depthPrepassAttachment.sType =
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthPrepassAttachment.imageView = m_DepthImage->view();
    depthPrepassAttachment.imageLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthPrepassAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthPrepassAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthPrepassAttachment.clearValue = clearDepth;

    VkRenderingInfo depthPrepassRenderingInfo{};
    depthPrepassRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    depthPrepassRenderingInfo.renderArea.offset = { 0, 0 };
    depthPrepassRenderingInfo.renderArea.extent = m_SwapChain.extent();
    depthPrepassRenderingInfo.layerCount = 1;
    depthPrepassRenderingInfo.colorAttachmentCount = 0;
    depthPrepassRenderingInfo.pColorAttachments = nullptr;
    depthPrepassRenderingInfo.pDepthAttachment = &depthPrepassAttachment;

    vkCmdBeginRendering(commandBuffer, &depthPrepassRenderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_DepthPrepassPipeline.handle());

    VkDescriptorSet depthDescriptorSet =
        m_DescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_DepthPrepassPipeline.layout(),
        0,
        1,
        &depthDescriptorSet,
        0,
        nullptr);

    for (const Model& model : m_Models)
    {
        model.draw(commandBuffer, m_DepthPrepassPipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);

    VkClearValue clearColor{};
    clearColor.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };

    VkRenderingAttachmentInfo gbufferAttachments[4]{};

    gbufferAttachments[0].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    gbufferAttachments[0].imageView = m_GBufferAlbedo->view();
    gbufferAttachments[0].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    gbufferAttachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    gbufferAttachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    gbufferAttachments[0].clearValue = clearColor;

    gbufferAttachments[1].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    gbufferAttachments[1].imageView = m_GBufferNormal->view();
    gbufferAttachments[1].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    gbufferAttachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    gbufferAttachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    gbufferAttachments[1].clearValue = clearColor;

    gbufferAttachments[2].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    gbufferAttachments[2].imageView = m_GBufferMaterial->view();
    gbufferAttachments[2].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    gbufferAttachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    gbufferAttachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    gbufferAttachments[2].clearValue = clearColor;

    gbufferAttachments[3].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    gbufferAttachments[3].imageView = m_GBufferPosition->view();
    gbufferAttachments[3].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    gbufferAttachments[3].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    gbufferAttachments[3].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    gbufferAttachments[3].clearValue = clearColor;

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = m_DepthImage->view();
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue = clearDepth;

    VkRenderingInfo gbufferRenderingInfo{};
    gbufferRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    gbufferRenderingInfo.renderArea.offset = { 0, 0 };
    gbufferRenderingInfo.renderArea.extent = m_SwapChain.extent();
    gbufferRenderingInfo.layerCount = 1;
    gbufferRenderingInfo.colorAttachmentCount = 4;
    gbufferRenderingInfo.pColorAttachments = gbufferAttachments;
    gbufferRenderingInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(commandBuffer, &gbufferRenderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_Pipeline.handle());

    VkDescriptorSet geometryDescriptorSet =
        m_DescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_Pipeline.layout(),
        0,
        1,
        &geometryDescriptorSet,
        0,
        nullptr);

    for (const Model& model : m_Models)
    {
        model.draw(commandBuffer, m_Pipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);

    transitionImage(
        commandBuffer,
        m_GBufferAlbedo->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferNormal->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferMaterial->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferPosition->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    VkRenderingAttachmentInfo hdrAttachment{};
    hdrAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    hdrAttachment.imageView = m_HDRColor->view();
    hdrAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    hdrAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    hdrAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    hdrAttachment.clearValue = clearColor;

    VkRenderingInfo lightingRenderingInfo{};
    lightingRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    lightingRenderingInfo.renderArea.offset = { 0, 0 };
    lightingRenderingInfo.renderArea.extent = m_SwapChain.extent();
    lightingRenderingInfo.layerCount = 1;
    lightingRenderingInfo.colorAttachmentCount = 1;
    lightingRenderingInfo.pColorAttachments = &hdrAttachment;
    lightingRenderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &lightingRenderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_LightingPipeline.handle());

    VkDescriptorSet lightingDescriptorSet =
        m_LightingDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_LightingPipeline.layout(),
        0,
        1,
        &lightingDescriptorSet,
        0,
        nullptr);


    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer);

    transitionImage(
        commandBuffer,
        m_HDRColor->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    transitionSwapChainImage(
        commandBuffer,
        imageIndex,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo swapchainAttachment{};
    swapchainAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    swapchainAttachment.imageView = m_SwapChain.imageViews()[imageIndex];
    swapchainAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    swapchainAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    swapchainAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    swapchainAttachment.clearValue = clearColor;

    VkRenderingInfo toneMappingRenderingInfo{};
    toneMappingRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    toneMappingRenderingInfo.renderArea.offset = { 0, 0 };
    toneMappingRenderingInfo.renderArea.extent = m_SwapChain.extent();
    toneMappingRenderingInfo.layerCount = 1;
    toneMappingRenderingInfo.colorAttachmentCount = 1;
    toneMappingRenderingInfo.pColorAttachments = &swapchainAttachment;
    toneMappingRenderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &toneMappingRenderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_ToneMappingPipeline.handle());

    VkDescriptorSet toneMappingDescriptorSet =
        m_ToneMappingDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_ToneMappingPipeline.layout(),
        0,
        1,
        &toneMappingDescriptorSet,
        0,
        nullptr);

    ToneMappingPushConstants pushConstants{};

    pushConstants.exposure =
        CalculateExposure(
            m_Camera.aperture(),
            m_Camera.shutterSpeed(),
            m_Camera.iso());

    vkCmdPushConstants(
        commandBuffer,
        m_ToneMappingPipeline.layout(),
        VK_SHADER_STAGE_FRAGMENT_BIT,
        0,
        sizeof(ToneMappingPushConstants),
        &pushConstants);

    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer);

    transitionSwapChainImage(
        commandBuffer,
        imageIndex,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

    transitionImage(
        commandBuffer,
        m_HDRColor->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferAlbedo->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferNormal->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferMaterial->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionImage(
        commandBuffer,
        m_GBufferPosition->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer");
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

void Renderer::transitionSwapChainImage(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = m_SwapChain.images()[imageIndex];

    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.srcAccessMask = VK_ACCESS_2_NONE;
        barrier.dstStageMask =
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask =
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
    {
        barrier.srcStageMask =
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask =
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.dstAccessMask = VK_ACCESS_2_NONE;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
        newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.srcAccessMask = VK_ACCESS_2_NONE;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.dstAccessMask = VK_ACCESS_2_NONE;
    }
    else
    {
        throw std::runtime_error("unsupported swapchain image transition");
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;

    dependencyInfo.pImageMemoryBarriers = &barrier;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}