#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <cstdint>

#include "LogicalDevice.h"
#include "Image.h"

class ToneMappingDescriptorManager
{
public:
    ToneMappingDescriptorManager() = default;

    ToneMappingDescriptorManager(
        LogicalDevice& logicalDevice,
        VkDescriptorSetLayout descriptorSetLayout,
        Image& hdrImage,
        uint32_t maxFramesInFlight);

    ~ToneMappingDescriptorManager();

    ToneMappingDescriptorManager(const ToneMappingDescriptorManager&) = delete;
    ToneMappingDescriptorManager& operator=(const ToneMappingDescriptorManager&) = delete;

    ToneMappingDescriptorManager(ToneMappingDescriptorManager&& other) noexcept;
    ToneMappingDescriptorManager& operator=(ToneMappingDescriptorManager&& other) noexcept;

    VkDescriptorSet set(uint32_t frameIndex) const { return m_DescriptorSets[frameIndex]; }

    void recreate(
        VkDescriptorSetLayout descriptorSetLayout,
        Image& hdrImage,
        uint32_t maxFramesInFlight);

private:
    void cleanup();

    void createSampler();
    void createDescriptorPool(uint32_t maxFramesInFlight);
    void createDescriptorSets(
        VkDescriptorSetLayout descriptorSetLayout,
        Image& hdrImage,
        uint32_t maxFramesInFlight);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkSampler m_Sampler = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_DescriptorSets;
};