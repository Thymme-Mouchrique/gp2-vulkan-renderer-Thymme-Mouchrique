#include "Renderer.h"
#include "VulkanGlobals.h"

#include <stdexcept>
#include <cmath>
#include <algorithm>
#include <iostream>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "RendererTypes.h"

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
    m_SwapChain(
        physicalDevice,
        logicalDevice,
        surface,
        window.width(),
        window.height())
{
    m_CommandSystem = CommandSystem(
        m_LogicalDevice,
        m_PhysicalDevice,
        MAX_FRAMES_IN_FLIGHT);

    m_Allocator = VulkanAllocator(
        m_Instance.handle(),
        m_PhysicalDevice,
        m_LogicalDevice);

    initializeRenderer();
}

void Renderer::initializeRenderer()
{
    printControls();

    createSwapChainResources();

    m_ShadowSystem = ShadowSystem(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_Allocator,
        m_CommandSystem,
        MAX_FRAMES_IN_FLIGHT);

    createPipelines();

    loadScene();
    collectTextureReferences();

    updateProjection();

    createUniformBuffers();

    createLightingResources();

    createIBLResources();
    createIBLPipelines();
    createIBLDescriptors();

    bakeIBL();

    createDescriptors();

    createSyncObjects();
}

void Renderer::createSwapChainResources()
{
    createDepthResources();
    createGBufferResources();
}

void Renderer::recreateSwapChainResources()
{
    cleanupSwapChainResources();
    createSwapChainResources();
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

    vkResetFences(m_LogicalDevice.handle(),1,&inFlightFence);

    VkCommandBuffer commandBuffer = m_CommandSystem.buffer(m_CurrentFrame);

    vkResetCommandBuffer(commandBuffer, 0);

    float currentTime = static_cast<float>(glfwGetTime());
    float deltaTime = currentTime - m_LastFrameTime;
    m_LastFrameTime = currentTime;

    handleControls(deltaTime);
    updateFpsCounter(deltaTime);

    m_Camera.updateMouseLook(m_Window);
    m_Camera.updateMovement(m_Window, deltaTime);

    updateUniformBuffer(static_cast<uint32_t>(m_CurrentFrame));

    m_ShadowSystem.updateLightMatrix(m_Models);
    m_ShadowSystem.updateUniformBuffer(static_cast<uint32_t>(m_CurrentFrame));

    m_LightingSystem.update(static_cast<uint32_t>(m_CurrentFrame),m_Camera, m_ShadowSystem.lightDirection());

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

    glfwGetFramebufferSize(
        m_Window.handle(),
        &width,
        &height);

    while (width == 0 || height == 0)
    {
        glfwGetFramebufferSize(
            m_Window.handle(),
            &width,
            &height);

        glfwWaitEvents();
    }

    vkDeviceWaitIdle(m_LogicalDevice.handle());

    m_CurrentFrame = 0;

    m_SwapChain.recreate(width, height);

    updateProjection();

    recreateSwapChainResources();

    recreatePipelines();

    recreateDescriptors();

    createSyncObjects();
}

float Renderer::calculateExposure(float aperture, float shutterSpeed, float iso) const
{
    const float ev100 = std::log2((aperture * aperture) / shutterSpeed * 100.0f / iso);

    return 1.0f / (1.2f * std::pow(2.0f, ev100));
}

VkFormat Renderer::findSupportedFormat(
    const std::vector<VkFormat>& candidates,
    VkImageTiling tiling,
    VkFormatFeatureFlags features) const
{
    for (const VkFormat format : candidates)
    {
        VkFormatProperties properties{};

        vkGetPhysicalDeviceFormatProperties(
            m_PhysicalDevice.handle(),
            format,
            &properties);

        if (tiling == VK_IMAGE_TILING_LINEAR)
        {
            if ((properties.linearTilingFeatures & features) == features)
            {
                return format;
            }
        }

        if (tiling == VK_IMAGE_TILING_OPTIMAL)
        {
            if ((properties.optimalTilingFeatures & features) == features)
            {
                return format;
            }
        }
    }

    throw std::runtime_error("failed to find supported format");
}

VkFormat Renderer::findDepthFormat() const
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

void Renderer::updateProjection()
{
    m_Camera.updateProjection(
        static_cast<float>(m_SwapChain.extent().width) /
        static_cast<float>(m_SwapChain.extent().height));
}

void Renderer::cleanup()
{
    vkDeviceWaitIdle(m_LogicalDevice.handle());

    m_ToneMappingDescriptorManager = {};
    m_LightingDescriptorManager = {};
    m_GeometryDescriptorManager = {};

    m_IrradianceDescriptorManager = {};
    m_EnvironmentCubeMapDescriptorManager = {};

    cleanupSwapChainResources();

    m_IrradianceMap.reset();
    m_EnvironmentCubeMap.reset();
    m_EnvironmentHDR.reset();

    m_TextureRefs.clear();
    m_Models.clear();
    m_UniformBuffers.clear();

    m_LightingSystem.cleanup();

    m_ToneMappingPipeline = {};
    m_LightingPipeline = {};
    m_DepthPrepassPipeline = {};
    m_GeometryPipeline = {};
}

void Renderer::cleanupSwapChainResources()
{
    m_HDRColor.reset();

    m_GBufferPosition.reset();
    m_GBufferMaterial.reset();
    m_GBufferNormal.reset();
    m_GBufferAlbedo.reset();

    m_DepthImage.reset();
}

void Renderer::createPipelines()
{
    m_GeometryPipeline = Pipeline(
        m_LogicalDevice,
        m_SwapChain,
        std::string(SHADER_DIR) + "/vert.spv",
        std::string(SHADER_DIR) + "/frag.spv");

    m_DepthPrepassPipeline = DepthPrepassPipeline(
        m_LogicalDevice,
        m_SwapChain,
        m_GeometryPipeline.descriptorSetLayout(),
        std::string(SHADER_DIR) + "/depth_prepass.vert.spv",
        std::string(SHADER_DIR) + "/depth_prepass.frag.spv",
        false,
        sizeof(PushConstantData),
        VK_CULL_MODE_BACK_BIT);

    m_ShadowPipeline = DepthPrepassPipeline(
        m_LogicalDevice,
        m_SwapChain,
        m_GeometryPipeline.descriptorSetLayout(),
        std::string(SHADER_DIR) + "/shadow.vert.spv",
        std::string(SHADER_DIR) + "/shadow.frag.spv",
        true,
        sizeof(ShadowPushConstants),
        VK_CULL_MODE_NONE);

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
}

void Renderer::recreatePipelines()
{
    m_GeometryPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/vert.spv",
        std::string(SHADER_DIR) + "/frag.spv");

    m_DepthPrepassPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/depth_prepass.vert.spv",
        std::string(SHADER_DIR) + "/depth_prepass.frag.spv",
        false,
        VK_CULL_MODE_BACK_BIT);

    m_ShadowPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/shadow.vert.spv",
        std::string(SHADER_DIR) + "/shadow.frag.spv",
        true,
        VK_CULL_MODE_NONE);

    m_LightingPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/lighting.frag.spv");

    m_ToneMappingPipeline.recreate(
        m_SwapChain,
        std::string(SHADER_DIR) + "/fullscreen.vert.spv",
        std::string(SHADER_DIR) + "/tonemap.frag.spv");
}

void Renderer::loadScene()
{
    m_Models.emplace_back(
        m_PhysicalDevice,
        m_LogicalDevice,
        m_CommandSystem,
        m_Allocator,
        std::string(ASSET_DIR) + "/Sponza/glTF/Sponza.gltf");
        //std::string(ASSET_DIR) + "/3DProj/1GD29_Mouchrique_Thymme_Retake.gltf");
}

void Renderer::collectTextureReferences()
{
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
        throw std::runtime_error(
            "too many textures for descriptor array");
    }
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

void Renderer::createLightingResources()
{
    m_LightingSystem.createBuffers(
        m_Allocator,
        MAX_FRAMES_IN_FLIGHT);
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
        ENVIRONMENT_CUBEMAP_SIZE,
        ENVIRONMENT_CUBEMAP_SIZE,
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

void Renderer::createIBLPipelines()
{
    m_EnvironmentCubeMapPipeline = CubeMapPipeline(
        m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/equirect_to_cubemap.frag.spv");

    m_IrradiancePipeline = CubeMapPipeline(
        m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/irradiance_convolution.frag.spv");
}

void Renderer::createIBLDescriptors()
{
    m_EnvironmentCubeMapDescriptorManager = CubeMapDescriptorManager(
        m_LogicalDevice,
        m_EnvironmentCubeMapPipeline.descriptorSetLayout(),
        m_EnvironmentHDR->image());

    m_IrradianceDescriptorManager = CubeMapDescriptorManager(
        m_LogicalDevice,
        m_IrradiancePipeline.descriptorSetLayout(),
        *m_EnvironmentCubeMap);
}

void Renderer::bakeIBL()
{
    renderEquirectangularToCubeMap();
    renderIrradianceMap();
}

void Renderer::createDescriptors()
{
    m_GeometryDescriptorManager = DescriptorManager(
        m_LogicalDevice,
        m_GeometryPipeline.descriptorSetLayout(),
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
        m_ShadowSystem.shadowMap(),
        m_ShadowSystem.sampler(),
        m_ShadowSystem.matrixBuffers(),
        m_LightingSystem.lightBuffers(),
        m_LightingSystem.cameraBuffers(),
        MAX_FRAMES_IN_FLIGHT);

    m_ToneMappingDescriptorManager = ToneMappingDescriptorManager(
        m_LogicalDevice,
        m_ToneMappingPipeline.descriptorSetLayout(),
        *m_HDRColor,
        MAX_FRAMES_IN_FLIGHT);
}

void Renderer::recreateDescriptors()
{
    m_ToneMappingDescriptorManager = {};
    m_LightingDescriptorManager = {};
    m_GeometryDescriptorManager = {};

    createDescriptors();
}

void Renderer::createSyncObjects()
{
    m_SyncObjects = SyncObjects(
        m_LogicalDevice,
        MAX_FRAMES_IN_FLIGHT,
        m_SwapChain.imageCount());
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



void Renderer::renderEquirectangularToCubeMap()
{
    renderToCubeMap(
        *m_EnvironmentCubeMap,
        m_EnvironmentCubeMapPipeline,
        m_EnvironmentCubeMapDescriptorManager,
        ENVIRONMENT_CUBEMAP_SIZE);
}

void Renderer::renderIrradianceMap()
{
    renderToCubeMap(
        *m_IrradianceMap,
        m_IrradiancePipeline,
        m_IrradianceDescriptorManager,
        IRRADIANCE_CUBEMAP_SIZE);
}

void Renderer::renderToCubeMap(
    Image& targetCubeMap,
    CubeMapPipeline& pipeline,
    CubeMapDescriptorManager& descriptorManager,
    uint32_t resolution)
{
    VkCommandBuffer commandBuffer =
        m_CommandSystem.beginSingleTime();

    targetCubeMap.transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        1,
        6);

    for (uint32_t face = 0; face < 6; ++face)
    {
        VkImageView faceView =
            targetCubeMap.createLayerView(face);

        VkRenderingAttachmentInfo colorAttachment{};
        colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colorAttachment.imageView = faceView;
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color =
        {
            {0.0f, 0.0f, 0.0f, 1.0f}
        };

        VkRenderingInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea.offset = { 0, 0 };
        renderingInfo.renderArea.extent =
        {
            resolution,
            resolution
        };
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;

        vkCmdBeginRendering(commandBuffer, &renderingInfo);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(resolution);
        viewport.height = static_cast<float>(resolution);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent =
        {
            resolution,
            resolution
        };

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipeline.handle());

        VkDescriptorSet descriptorSet =
            descriptorManager.set();

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipeline.layout(),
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
            pipeline.layout(),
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

    targetCubeMap.transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1,
        6);

    m_CommandSystem.endSingleTime(commandBuffer);
}

void Renderer::recordCommandBuffer(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex)
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to begin recording command buffer");
    }

    recordDepthPrepass(commandBuffer);

    m_ShadowSystem.recordPass(
        commandBuffer,
        m_ShadowPipeline,
        m_GeometryDescriptorManager.set(m_CurrentFrame),
        m_Models);

    m_ShadowSystem.transitionToSampled(commandBuffer);

    recordGeometryPass(commandBuffer);

    transitionGBuffer(
        commandBuffer,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    recordLightingPass(commandBuffer);

    transitionImage(
        commandBuffer,
        m_HDRColor->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    recordToneMappingPass(commandBuffer, imageIndex);

    transitionImage(
        commandBuffer,
        m_HDRColor->handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    transitionGBuffer(
        commandBuffer,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    m_ShadowSystem.transitionToAttachment(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to record command buffer");
    }
}

void Renderer::recordDepthPrepass(VkCommandBuffer commandBuffer)
{
    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = m_DepthImage->view();
    depthAttachment.imageLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue = clearDepth;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = m_SwapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 0;
    renderingInfo.pColorAttachments = nullptr;
    renderingInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(m_SwapChain.extent().width);
    viewport.height = static_cast<float>(m_SwapChain.extent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = m_SwapChain.extent();

    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_DepthPrepassPipeline.handle());

    VkDescriptorSet descriptorSet =
        m_GeometryDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_DepthPrepassPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    for (const Model& model : m_Models)
    {
        model.draw(commandBuffer, m_DepthPrepassPipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);
}

void Renderer::recordGeometryPass(VkCommandBuffer commandBuffer)
{
    VkClearValue clearColor{};
    clearColor.color = { { 0.0f, 0.0f, 0.0f, 0.0f } };

    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo gbufferAttachments[4]{};

    Image* gbufferImages[4] =
    {
        m_GBufferAlbedo.get(),
        m_GBufferNormal.get(),
        m_GBufferMaterial.get(),
        m_GBufferPosition.get()
    };

    for (uint32_t i = 0; i < 4; ++i)
    {
        gbufferAttachments[i].sType =
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        gbufferAttachments[i].imageView = gbufferImages[i]->view();
        gbufferAttachments[i].imageLayout =
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        gbufferAttachments[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gbufferAttachments[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gbufferAttachments[i].clearValue = clearColor;
    }

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = m_DepthImage->view();
    depthAttachment.imageLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue = clearDepth;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = m_SwapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 4;
    renderingInfo.pColorAttachments = gbufferAttachments;
    renderingInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_GeometryPipeline.handle());

    VkDescriptorSet descriptorSet =
        m_GeometryDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_GeometryPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    for (const Model& model : m_Models)
    {
        model.draw(commandBuffer, m_GeometryPipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);
}

void Renderer::recordLightingPass(VkCommandBuffer commandBuffer)
{
    VkClearValue clearColor{};
    clearColor.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };

    VkRenderingAttachmentInfo hdrAttachment{};
    hdrAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    hdrAttachment.imageView = m_HDRColor->view();
    hdrAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    hdrAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    hdrAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    hdrAttachment.clearValue = clearColor;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = m_SwapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &hdrAttachment;
    renderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_LightingPipeline.handle());

    VkDescriptorSet descriptorSet =
        m_LightingDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_LightingPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    LightingPushConstants lightingPush{};
    lightingPush.iblFactor = m_IBLFactor;
    lightingPush.debugMode = m_DebugMode;

    vkCmdPushConstants(
        commandBuffer,
        m_LightingPipeline.layout(),
        VK_SHADER_STAGE_FRAGMENT_BIT,
        0,
        sizeof(LightingPushConstants),
        &lightingPush);

    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer);
}

void Renderer::recordToneMappingPass(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex)
{
    VkClearValue clearColor{};
    clearColor.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };

    transitionSwapChainImage(
        commandBuffer,
        imageIndex,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo swapchainAttachment{};
    swapchainAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    swapchainAttachment.imageView = m_SwapChain.imageViews()[imageIndex];
    swapchainAttachment.imageLayout =
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    swapchainAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    swapchainAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    swapchainAttachment.clearValue = clearColor;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = m_SwapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &swapchainAttachment;
    renderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_ToneMappingPipeline.handle());

    VkDescriptorSet descriptorSet =
        m_ToneMappingDescriptorManager.set(m_CurrentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_ToneMappingPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    ToneMappingPushConstants pushConstants{};
    pushConstants.exposure =
        calculateExposure(
            m_Camera.aperture(),
            m_Camera.shutterSpeed(),
            m_Camera.iso()) *
        m_ExposureMultiplier;

    pushConstants.debugMode = m_DebugMode;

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
}

void Renderer::transitionGBuffer(
    VkCommandBuffer commandBuffer,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    for (Image* image :
        {
            m_GBufferAlbedo.get(),
            m_GBufferNormal.get(),
            m_GBufferMaterial.get(),
            m_GBufferPosition.get()
        })
    {
        transitionImage(
            commandBuffer,
            image->handle(),
            VK_IMAGE_ASPECT_COLOR_BIT,
            oldLayout,
            newLayout);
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

bool Renderer::isKeyPressedOnce(int key)
{
    if (key < 0 || key >= static_cast<int>(m_PreviousKeyStates.size()))
    {
        return false;
    }

    const bool isDown =
        glfwGetKey(m_Window.handle(), key) == GLFW_PRESS;

    const bool wasDown =
        m_PreviousKeyStates[static_cast<size_t>(key)];

    m_PreviousKeyStates[static_cast<size_t>(key)] = isDown;

    return isDown && !wasDown;
}

void Renderer::handleControls(float deltaTime)
{
    const float exposureSpeed = 1.5f;
    const float iblSpeed = 0.5f;

    // simple sun animation for demonstr.
    if (m_AnimateSun)
    {
        m_SunAnimationTime += deltaTime * 0.35f;

        glm::vec3 direction = glm::normalize(glm::vec3(std::cos(m_SunAnimationTime) * 0.65f, -5.45f, std::sin(m_SunAnimationTime) * 0.65f));

        m_ShadowSystem.setLightDirection(direction);
    }
    else
    {
        m_ShadowSystem.setLightDirection( glm::normalize(glm::vec3(-0.45f, -5.40f, -0.80f)));
    }

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_KP_ADD) == GLFW_PRESS)
    {
        m_ExposureMultiplier += exposureSpeed * deltaTime;
    }

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS)
    {
        m_ExposureMultiplier -= exposureSpeed * deltaTime;
    }

    m_ExposureMultiplier = std::clamp(m_ExposureMultiplier, 0.05f, 10.0f);

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_I) == GLFW_PRESS)
    {
        m_IBLFactor += iblSpeed * deltaTime;
    }

    if (glfwGetKey(m_Window.handle(), GLFW_KEY_K) == GLFW_PRESS)
    {
        m_IBLFactor -= iblSpeed * deltaTime;
    }

    m_IBLFactor = std::clamp(m_IBLFactor, 0.0f, 2.0f);

    if (isKeyPressedOnce(GLFW_KEY_L))
    {
        m_AnimateSun = !m_AnimateSun;
    }
    if (isKeyPressedOnce(GLFW_KEY_F10))
    {
        m_PrintFps = !m_PrintFps;
        m_FpsFrameCounter = 0;
        m_FpsTimer = 0.0f;

        std::cout << "FPS print: " << (m_PrintFps ? "enabled" : "disabled") << '\n';
    }

    auto setDebugMode = [&](int mode, const char* name)
        {
            m_DebugMode = mode;
            std::cout << "Debug mode: " << name << '\n';
        };

    if (isKeyPressedOnce(GLFW_KEY_F1)) setDebugMode(0, "Final render");
    if (isKeyPressedOnce(GLFW_KEY_F2)) setDebugMode(1, "Position buffer");
    if (isKeyPressedOnce(GLFW_KEY_F3)) setDebugMode(2, "Normal buffer");
    if (isKeyPressedOnce(GLFW_KEY_F4)) setDebugMode(3, "Albedo buffer");
    if (isKeyPressedOnce(GLFW_KEY_F5)) setDebugMode(4, "Material properties");
    if (isKeyPressedOnce(GLFW_KEY_F6)) setDebugMode(5, "Metallic");
    if (isKeyPressedOnce(GLFW_KEY_F7)) setDebugMode(6, "Roughness");
    if (isKeyPressedOnce(GLFW_KEY_F8)) setDebugMode(7, "Alpha channel");
    if (isKeyPressedOnce(GLFW_KEY_F9)) setDebugMode(8, "Shadow visibility");
}

void Renderer::updateFpsCounter(float deltaTime)
{
    if (!m_PrintFps)
    {
        return;
    }

    ++m_FpsFrameCounter;
    m_FpsTimer += deltaTime;

    if (m_FpsTimer >= 1.0f)
    {
        const int fps = static_cast<int>(static_cast<float>(m_FpsFrameCounter) / m_FpsTimer + 0.5f);

        std::cout << "FPS: " << fps << '\n';

        m_FpsFrameCounter = 0;
        m_FpsTimer = 0.0f;
    }
}

void Renderer::printControls() const
{
    std::cout << "\n";
    std::cout << "================ Renderer Controls ================\n";

    std::cout << "\nCamera Movement\n";
    std::cout << "W      - Move Forward\n";
    std::cout << "S      - Move Back\n";
    std::cout << "A      - Move Left\n";
    std::cout << "D      - Move Right\n";
    std::cout << "E      - Move Up\n";
    std::cout << "Q      - Move Down\n";
    std::cout << "SHIFT  - Hold while moving to move slower\n";
    std::cout << "LMB    - Capture mouse / look around\n";
    std::cout << "ESC    - Release mouse\n";

    std::cout << "\nRendering Controls\n";
    std::cout << "Numpad + - Increase Exposure\n";
    std::cout << "Numpad - - Decrease Exposure\n";
    std::cout << "I        - Increase IBL Factor\n";
    std::cout << "K        - Decrease IBL Factor\n";
    std::cout << "L        - Toggle Sun Animation\n";

    std::cout << "\nDebug Visualization\n";
    std::cout << "F1  - Final Render\n";
    std::cout << "F2  - World position buffer\n";
    std::cout << "F3  - Normal Buffer\n";
    std::cout << "F4  - Albedo Buffer\n";
    std::cout << "F5  - Material Properties\n";
    std::cout << "F6  - Metallic Visualization\n";
    std::cout << "F7  - Roughness Visualization\n";
    std::cout << "F8  - Alpha Channel\n";
    std::cout << "F9  - Shadow Visibility\n";
    std::cout << "F10 - Toggle FPS printing\n";
    std::cout << "\n===================================================\n\n";
}