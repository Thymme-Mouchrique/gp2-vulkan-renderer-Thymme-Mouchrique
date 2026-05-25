#pragma once

#include <vulkan/vulkan.h>

#include "LogicalDevice.h"
#include "Texture.h"

class CubeMapDescriptorManager
{
public:
    CubeMapDescriptorManager() = default;

    CubeMapDescriptorManager(
        LogicalDevice& logicalDevice,
        VkDescriptorSetLayout descriptorSetLayout,
        Texture& sourceTexture);

    ~CubeMapDescriptorManager();

    CubeMapDescriptorManager(const CubeMapDescriptorManager&) = delete;
    CubeMapDescriptorManager& operator=(const CubeMapDescriptorManager&) = delete;

    CubeMapDescriptorManager(CubeMapDescriptorManager&& other) noexcept;
    CubeMapDescriptorManager& operator=(CubeMapDescriptorManager&& other) noexcept;

    VkDescriptorSet set() const { return m_DescriptorSet; }

private:
    void cleanup();

    void createSampler();
    void createDescriptorPool();
    void createDescriptorSet(
        VkDescriptorSetLayout descriptorSetLayout,
        Texture& sourceTexture);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkSampler m_Sampler = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet m_DescriptorSet = VK_NULL_HANDLE;
};