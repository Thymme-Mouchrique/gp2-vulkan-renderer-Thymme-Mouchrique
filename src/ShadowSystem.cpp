#include "ShadowSystem.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

#include <glm/gtc/matrix_transform.hpp>

#include "RendererTypes.h"

ShadowSystem::ShadowSystem(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VulkanAllocator& allocator,
    CommandSystem& commandSystem,
    uint32_t maxFramesInFlight)
    : m_LogicalDevice(&logicalDevice)
{
    createShadowResources(
        physicalDevice,
        logicalDevice,
        allocator,
        commandSystem);

    createShadowSampler(logicalDevice);

    createShadowUniformBuffers(
        allocator,
        maxFramesInFlight);
}

ShadowSystem::~ShadowSystem()
{
    cleanup();
}

ShadowSystem::ShadowSystem(ShadowSystem&& other) noexcept
{
    *this = std::move(other);
}

ShadowSystem& ShadowSystem::operator=(ShadowSystem&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_ShadowMap = std::move(other.m_ShadowMap);
        m_ShadowSampler = other.m_ShadowSampler;
        m_ShadowMatrixBuffers = std::move(other.m_ShadowMatrixBuffers);
        m_LightViewProj = other.m_LightViewProj;
        m_LightDirection = other.m_LightDirection;

        other.m_LogicalDevice = nullptr;
        other.m_ShadowSampler = VK_NULL_HANDLE;
        other.m_LightViewProj = glm::mat4(1.0f);
    }

    return *this;
}

void ShadowSystem::cleanup()
{
    if (m_LogicalDevice && m_ShadowSampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(
            m_LogicalDevice->handle(),
            m_ShadowSampler,
            nullptr);

        m_ShadowSampler = VK_NULL_HANDLE;
    }

    m_ShadowMatrixBuffers.clear();
    m_ShadowMap.reset();
}

void ShadowSystem::createShadowResources(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VulkanAllocator& allocator,
    CommandSystem& commandSystem)
{
    constexpr VkFormat shadowFormat = VK_FORMAT_D32_SFLOAT;

    m_ShadowMap = std::make_unique<Image>(
        allocator,
        physicalDevice,
        logicalDevice,
        SHADOW_MAP_SIZE,
        SHADOW_MAP_SIZE,
        shadowFormat,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_DEPTH_BIT,
        1);

    VkCommandBuffer commandBuffer =
        commandSystem.beginSingleTime();

    m_ShadowMap->transitionLayout(
        commandBuffer,
        shadowFormat,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        1);

    commandSystem.endSingleTime(commandBuffer);
}

void ShadowSystem::createShadowSampler(LogicalDevice& logicalDevice)
{
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;

    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;

    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;

    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;

    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;

    samplerInfo.compareEnable = VK_TRUE;
    samplerInfo.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;

    if (vkCreateSampler(
        logicalDevice.handle(),
        &samplerInfo,
        nullptr,
        &m_ShadowSampler) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create shadow sampler");
    }
}

void ShadowSystem::createShadowUniformBuffers(
    VulkanAllocator& allocator,
    uint32_t maxFramesInFlight)
{
    const VkDeviceSize bufferSize = sizeof(glm::mat4);

    m_ShadowMatrixBuffers.clear();
    m_ShadowMatrixBuffers.reserve(maxFramesInFlight);

    for (uint32_t i = 0; i < maxFramesInFlight; ++i)
    {
        Buffer buffer(
            allocator,
            bufferSize,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT);

        buffer.map();

        m_ShadowMatrixBuffers.push_back(std::move(buffer));
    }
}

void ShadowSystem::updateLightMatrix(const std::vector<Model>& models)
{
    if (models.empty())
    {
        m_LightViewProj = glm::mat4(1.0f);
        return;
    }

    glm::vec3 sceneMin(std::numeric_limits<float>::max());
    glm::vec3 sceneMax(std::numeric_limits<float>::lowest());

    for (const Model& model : models)
    {
        sceneMin = glm::min(sceneMin, model.minBounds());
        sceneMax = glm::max(sceneMax, model.maxBounds());
    }

    const glm::vec3 sceneCenter = (sceneMin + sceneMax) * 0.5f;

    const float sceneRadius = glm::length(sceneMax - sceneCenter);

    const glm::vec3 lightPosition = sceneCenter - m_LightDirection * sceneRadius;

    glm::vec3 up(0.0f, 1.0f, 0.0f);

    if (std::abs(glm::dot(up, m_LightDirection)) > 0.95f)
    {
        up = glm::vec3(0.0f, 0.0f, 1.0f);
    }

    const glm::mat4 lightView = glm::lookAt(lightPosition, sceneCenter, up);

    glm::vec3 minLS(std::numeric_limits<float>::max());
    glm::vec3 maxLS(std::numeric_limits<float>::lowest());

    for (int x = 0; x < 2; ++x)
    {
        for (int y = 0; y < 2; ++y)
        {
            for (int z = 0; z < 2; ++z)
            {
                const glm::vec3 corner(
                    x ? sceneMax.x : sceneMin.x,
                    y ? sceneMax.y : sceneMin.y,
                    z ? sceneMax.z : sceneMin.z);

                const glm::vec4 transformed = lightView * glm::vec4(corner, 1.0f);

                minLS = glm::min(minLS, glm::vec3(transformed));
                maxLS = glm::max(maxLS, glm::vec3(transformed));
            }
        }
    }

    constexpr float padding = 50.0f;

    const float nearPlane = std::max(0.1f, -maxLS.z - padding);

    const float farPlane = -minLS.z + padding;

    const glm::mat4 lightProjection =
        glm::orthoRH_ZO(
            minLS.x - padding,
            maxLS.x + padding,
            minLS.y - padding,
            maxLS.y + padding,
            nearPlane,
            farPlane);

    m_LightViewProj = lightProjection * lightView;
}

void ShadowSystem::updateUniformBuffer(uint32_t currentFrame)
{
    m_ShadowMatrixBuffers[currentFrame].write(
        &m_LightViewProj,
        sizeof(glm::mat4));
}

void ShadowSystem::recordPass(
    VkCommandBuffer commandBuffer,
    DepthPrepassPipeline& shadowPipeline,
    VkDescriptorSet geometryDescriptorSet,
    const std::vector<Model>& models)
{
    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = m_ShadowMap->view();
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue =  clearDepth;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType =VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset ={ 0, 0 };
    renderingInfo.renderArea.extent = { SHADOW_MAP_SIZE, SHADOW_MAP_SIZE };
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 0;
    renderingInfo.pColorAttachments = nullptr;
    renderingInfo.pDepthAttachment =&depthAttachment;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(SHADOW_MAP_SIZE);
    viewport.height = static_cast<float>(SHADOW_MAP_SIZE);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = { SHADOW_MAP_SIZE, SHADOW_MAP_SIZE };

    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        shadowPipeline.handle());

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        shadowPipeline.layout(),
        0,
        1,
        &geometryDescriptorSet,
        0,
        nullptr);

    for (const Model& model : models)
    {
        ShadowPushConstants pushConstants{};
        pushConstants.lightViewProj = m_LightViewProj;
        pushConstants.model = model.modelMatrix();

        vkCmdPushConstants(
            commandBuffer,
            shadowPipeline.layout(),
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(pushConstants),
            &pushConstants);

        model.drawShadow(commandBuffer);
    }

    vkCmdEndRendering(commandBuffer);
}

void ShadowSystem::transitionToSampled(VkCommandBuffer commandBuffer)
{
    transitionShadowMap(
        commandBuffer,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
}

void ShadowSystem::transitionToAttachment(VkCommandBuffer commandBuffer)
{
    transitionShadowMap(
        commandBuffer,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
}

void ShadowSystem::transitionShadowMap(
    VkCommandBuffer commandBuffer,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.oldLayout = oldLayout;
    barrier.newLayout =newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image =m_ShadowMap->handle();

    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    if (oldLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask =VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    }
    else
    {
        throw std::runtime_error("unsupported shadow map transition");
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}

Image& ShadowSystem::shadowMap()
{
    return *m_ShadowMap;
}

const Image& ShadowSystem::shadowMap() const
{
    return *m_ShadowMap;
}

VkSampler ShadowSystem::sampler() const
{
    return m_ShadowSampler;
}

const std::vector<Buffer>& ShadowSystem::matrixBuffers() const
{
    return m_ShadowMatrixBuffers;
}

const glm::mat4& ShadowSystem::lightViewProjection() const
{
    return m_LightViewProj;
}

const glm::vec3& ShadowSystem::lightDirection() const
{
    return m_LightDirection;
}