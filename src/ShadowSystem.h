#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

#include "Buffer.h"
#include "CommandSystem.h"
#include "DepthPrepassPipeline.h"
#include "Image.h"
#include "LogicalDevice.h"
#include "Model.h"
#include "PhysicalDevice.h"
#include "VulkanAllocator.h"

class ShadowSystem final
{
public:
    static constexpr uint32_t SHADOW_MAP_SIZE = 4096;

public:
    ShadowSystem() = default;

    ShadowSystem(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VulkanAllocator& allocator,
        CommandSystem& commandSystem,
        uint32_t maxFramesInFlight);

    ~ShadowSystem();

    ShadowSystem(const ShadowSystem&) = delete;
    ShadowSystem& operator=(const ShadowSystem&) = delete;

    ShadowSystem(ShadowSystem&& other) noexcept;
    ShadowSystem& operator=(ShadowSystem&& other) noexcept;

    void cleanup();

    void updateLightMatrix(const std::vector<Model>& models);
    void updateUniformBuffer(uint32_t currentFrame);

    void recordPass(
        VkCommandBuffer commandBuffer,
        DepthPrepassPipeline& shadowPipeline,
        VkDescriptorSet geometryDescriptorSet,
        const std::vector<Model>& models);

    void transitionToSampled(VkCommandBuffer commandBuffer);
    void transitionToAttachment(VkCommandBuffer commandBuffer);

    Image& shadowMap();
    const Image& shadowMap() const;

    VkSampler sampler() const;
    const std::vector<Buffer>& matrixBuffers() const;

    const glm::mat4& lightViewProjection() const;
    const glm::vec3& lightDirection() const;
    void setLightDirection(const glm::vec3& direction);

private:
    void createShadowResources(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VulkanAllocator& allocator,
        CommandSystem& commandSystem);

    void createShadowSampler(LogicalDevice& logicalDevice);

    void createShadowUniformBuffers(
        VulkanAllocator& allocator,
        uint32_t maxFramesInFlight);

    void transitionShadowMap(
        VkCommandBuffer commandBuffer,
        VkImageLayout oldLayout,
        VkImageLayout newLayout);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    std::unique_ptr<Image> m_ShadowMap;
    VkSampler m_ShadowSampler = VK_NULL_HANDLE;

    std::vector<Buffer> m_ShadowMatrixBuffers;

    glm::mat4 m_LightViewProj{ 1.0f };

    glm::vec3 m_LightDirection = glm::normalize(glm::vec3(-0.45f, -5.40f, -0.80f));
};