#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <cstdint>

#include "LogicalDevice.h"
#include "Image.h"
#include "Buffer.h"

class LightingDescriptorManager
{
public:
    LightingDescriptorManager() = default;

    LightingDescriptorManager(
        LogicalDevice& logicalDevice,
        VkDescriptorSetLayout descriptorSetLayout,
        Image& albedoImage,
        Image& normalImage,
        Image& materialImage,
        Image& positionImage,
        Image& environmentCubeMap,
        Image& irradianceMap,
        Image& shadowMap,
        VkSampler shadowSampler,
        const std::vector<Buffer>& shadowMatrixBuffers,
        const std::vector<Buffer>& lightBuffers,
        const std::vector<Buffer>& lightingCameraBuffers,
        uint32_t maxFramesInFlight);

    ~LightingDescriptorManager();

    LightingDescriptorManager(const LightingDescriptorManager&) = delete;
    LightingDescriptorManager& operator=(const LightingDescriptorManager&) = delete;

    LightingDescriptorManager(LightingDescriptorManager&& other) noexcept;
    LightingDescriptorManager& operator=(LightingDescriptorManager&& other) noexcept;

    VkDescriptorSet set(uint32_t frameIndex) const
    {
        return m_DescriptorSets[frameIndex];
    }

    void recreate(
        VkDescriptorSetLayout descriptorSetLayout,
        Image& albedoImage,
        Image& normalImage,
        Image& materialImage,
        Image& positionImage,
        Image& environmentCubeMap,
        Image& irradianceMap,
        Image& shadowMap,
        VkSampler shadowSampler,
        const std::vector<Buffer>& shadowMatrixBuffers,
        const std::vector<Buffer>& lightBuffers,
        const std::vector<Buffer>& lightingCameraBuffers,
        uint32_t maxFramesInFlight);

private:
    void cleanup();

    void createSampler();
    void createDescriptorPool(uint32_t maxFramesInFlight);

    void createDescriptorSets(
        VkDescriptorSetLayout descriptorSetLayout,
        Image& albedoImage,
        Image& normalImage,
        Image& materialImage,
        Image& positionImage,
        Image& environmentCubeMap,
        Image& irradianceMap,
        Image& shadowMap,
        VkSampler shadowSampler,
        const std::vector<Buffer>& shadowMatrixBuffers,
        const std::vector<Buffer>& lightBuffers,
        const std::vector<Buffer>& lightingCameraBuffers,
        uint32_t maxFramesInFlight);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkSampler m_Sampler = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;

    std::vector<VkDescriptorSet> m_DescriptorSets;
};