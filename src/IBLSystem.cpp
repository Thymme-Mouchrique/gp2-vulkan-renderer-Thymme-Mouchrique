#include "IBLSystem.h"
#include "VulkanGlobals.h"

#include <stdexcept>
#include <string>

IBLSystem::IBLSystem(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator)
{
    create(
        physicalDevice,
        logicalDevice,
        commandSystem,
        allocator);
}

void IBLSystem::create(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator)
{
    cleanup();

    m_PhysicalDevice = &physicalDevice;
    m_LogicalDevice = &logicalDevice;
    m_CommandSystem = &commandSystem;
    m_Allocator = &allocator;

    createResources();
    createPipelines();
    createDescriptors();
    bake();
}

void IBLSystem::cleanup()
{
    m_IrradianceDescriptorManager = {};
    m_EnvironmentCubeMapDescriptorManager = {};

    m_IrradiancePipeline = {};
    m_EnvironmentCubeMapPipeline = {};

    m_IrradianceMap.reset();
    m_EnvironmentCubeMap.reset();
    m_EnvironmentHDR.reset();

    m_Allocator = nullptr;
    m_CommandSystem = nullptr;
    m_LogicalDevice = nullptr;
    m_PhysicalDevice = nullptr;
}

Image& IBLSystem::environmentMap()
{
    if (!m_EnvironmentCubeMap)
    {
        throw std::runtime_error("IBL environment map has not been created");
    }

    return *m_EnvironmentCubeMap;
}

Image& IBLSystem::irradianceMap()
{
    if (!m_IrradianceMap)
    {
        throw std::runtime_error("IBL irradiance map has not been created");
    }

    return *m_IrradianceMap;
}

const Image& IBLSystem::environmentMap() const
{
    if (!m_EnvironmentCubeMap)
    {
        throw std::runtime_error("IBL environment map has not been created");
    }

    return *m_EnvironmentCubeMap;
}

const Image& IBLSystem::irradianceMap() const
{
    if (!m_IrradianceMap)
    {
        throw std::runtime_error("IBL irradiance map has not been created");
    }

    return *m_IrradianceMap;
}

void IBLSystem::createResources()
{
    m_EnvironmentHDR = std::make_unique<Texture>(
        *m_PhysicalDevice,
        *m_LogicalDevice,
        *m_CommandSystem,
        *m_Allocator,
        std::string(TEXTURE_DIR) + "/hdr/circus_arena_4k.hdr");

    m_EnvironmentCubeMap = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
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
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        IRRADIANCE_CUBEMAP_SIZE,
        IRRADIANCE_CUBEMAP_SIZE,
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

void IBLSystem::createPipelines()
{
    m_EnvironmentCubeMapPipeline = CubeMapPipeline(
        *m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/equirect_to_cubemap.frag.spv");

    m_IrradiancePipeline = CubeMapPipeline(
        *m_LogicalDevice,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        std::string(SHADER_DIR) + "/cubemap.vert.spv",
        std::string(SHADER_DIR) + "/irradiance_convolution.frag.spv");
}

void IBLSystem::createDescriptors()
{
    m_EnvironmentCubeMapDescriptorManager = CubeMapDescriptorManager(
        *m_LogicalDevice,
        m_EnvironmentCubeMapPipeline.descriptorSetLayout(),
        m_EnvironmentHDR->image());

    m_IrradianceDescriptorManager = CubeMapDescriptorManager(
        *m_LogicalDevice,
        m_IrradiancePipeline.descriptorSetLayout(),
        *m_EnvironmentCubeMap);
}

void IBLSystem::bake()
{
    renderEquirectangularToCubeMap();
    renderIrradianceMap();
}

void IBLSystem::renderEquirectangularToCubeMap()
{
    renderToCubeMap(
        *m_EnvironmentCubeMap,
        m_EnvironmentCubeMapPipeline,
        m_EnvironmentCubeMapDescriptorManager,
        ENVIRONMENT_CUBEMAP_SIZE);
}

void IBLSystem::renderIrradianceMap()
{
    renderToCubeMap(
        *m_IrradianceMap,
        m_IrradiancePipeline,
        m_IrradianceDescriptorManager,
        IRRADIANCE_CUBEMAP_SIZE);
}

void IBLSystem::renderToCubeMap(
    Image& targetCubeMap,
    CubeMapPipeline& pipeline,
    CubeMapDescriptorManager& descriptorManager,
    uint32_t resolution)
{
    VkCommandBuffer commandBuffer =
        m_CommandSystem->beginSingleTime();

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
            m_LogicalDevice->handle(),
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

    m_CommandSystem->endSingleTime(commandBuffer);
}