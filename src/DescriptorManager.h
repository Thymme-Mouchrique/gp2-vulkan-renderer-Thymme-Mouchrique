#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <memory>
#include <cstdint>

#include "LogicalDevice.h"
#include "Buffer.h"
#include "Texture.h"

class DescriptorManager
{
public:
    static constexpr uint32_t MAX_TEXTURES = 128;

    DescriptorManager() = default;

    DescriptorManager(
        LogicalDevice& logicalDevice,
        VkDescriptorSetLayout descriptorSetLayout,
        const std::vector<Buffer>& uniformBuffers,
        const std::vector<Texture*>& textures,
        uint32_t maxFramesInFlight);

    ~DescriptorManager();

    DescriptorManager(const DescriptorManager&) = delete;
    DescriptorManager& operator=(const DescriptorManager&) = delete;

    DescriptorManager(DescriptorManager&& other) noexcept;
    DescriptorManager& operator=(DescriptorManager&& other) noexcept;

    VkDescriptorSet set(uint32_t frameIndex) const { return m_DescriptorSets[frameIndex]; }

    void recreate(
        VkDescriptorSetLayout descriptorSetLayout,
        const std::vector<Buffer>& uniformBuffers,
        const std::vector<Texture*>& textures,
        uint32_t maxFramesInFlight);

private:
    void cleanup();

    void createDescriptorPool(uint32_t maxFramesInFlight);
    void createDescriptorSets(
        VkDescriptorSetLayout descriptorSetLayout,
        const std::vector<Buffer>& uniformBuffers,
        const std::vector<Texture*>& textures,
        uint32_t maxFramesInFlight);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_DescriptorSets;
};
