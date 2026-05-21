#include "ToneMappingDescriptorManager.h"

#include <array>
#include <stdexcept>
#include <utility>

ToneMappingDescriptorManager::ToneMappingDescriptorManager(
    LogicalDevice& logicalDevice,
    VkDescriptorSetLayout descriptorSetLayout,
    Image& hdrImage,
    uint32_t maxFramesInFlight)
    : m_LogicalDevice(&logicalDevice)
{
    createSampler();
    createDescriptorPool(maxFramesInFlight);
    createDescriptorSets(
        descriptorSetLayout,
        hdrImage,
        maxFramesInFlight);
}

ToneMappingDescriptorManager::~ToneMappingDescriptorManager()
{
    cleanup();
}

ToneMappingDescriptorManager::ToneMappingDescriptorManager(
    ToneMappingDescriptorManager&& other) noexcept
{
    *this = std::move(other);
}

ToneMappingDescriptorManager& ToneMappingDescriptorManager::operator=(
    ToneMappingDescriptorManager&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_Sampler = other.m_Sampler;
        m_DescriptorPool = other.m_DescriptorPool;
        m_DescriptorSets = std::move(other.m_DescriptorSets);

        other.m_LogicalDevice = nullptr;
        other.m_Sampler = VK_NULL_HANDLE;
        other.m_DescriptorPool = VK_NULL_HANDLE;
    }

    return *this;
}

void ToneMappingDescriptorManager::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    if (m_DescriptorPool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(
            m_LogicalDevice->handle(),
            m_DescriptorPool,
            nullptr);

        m_DescriptorPool = VK_NULL_HANDLE;
    }

    if (m_Sampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(
            m_LogicalDevice->handle(),
            m_Sampler,
            nullptr);

        m_Sampler = VK_NULL_HANDLE;
    }

    m_DescriptorSets.clear();
}

void ToneMappingDescriptorManager::recreate(
    VkDescriptorSetLayout descriptorSetLayout,
    Image& hdrImage,
    uint32_t maxFramesInFlight)
{
    cleanup();

    createSampler();
    createDescriptorPool(maxFramesInFlight);
    createDescriptorSets(
        descriptorSetLayout,
        hdrImage,
        maxFramesInFlight);
}

void ToneMappingDescriptorManager::createSampler()
{
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;
    samplerInfo.mipLodBias = 0.0f;

    if (vkCreateSampler(
        m_LogicalDevice->handle(),
        &samplerInfo,
        nullptr,
        &m_Sampler) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create tone mapping sampler");
    }
}

void ToneMappingDescriptorManager::createDescriptorPool(uint32_t maxFramesInFlight)
{
    VkDescriptorPoolSize poolSize{};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = maxFramesInFlight;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = maxFramesInFlight;

    if (vkCreateDescriptorPool(
        m_LogicalDevice->handle(),
        &poolInfo,
        nullptr,
        &m_DescriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create tone mapping descriptor pool");
    }
}

void ToneMappingDescriptorManager::createDescriptorSets(
    VkDescriptorSetLayout descriptorSetLayout,
    Image& hdrImage,
    uint32_t maxFramesInFlight)
{
    std::vector<VkDescriptorSetLayout> layouts(
        maxFramesInFlight,
        descriptorSetLayout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = m_DescriptorPool;
    allocInfo.descriptorSetCount = maxFramesInFlight;
    allocInfo.pSetLayouts = layouts.data();

    m_DescriptorSets.resize(maxFramesInFlight);

    if (vkAllocateDescriptorSets(
        m_LogicalDevice->handle(),
        &allocInfo,
        m_DescriptorSets.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate tone mapping descriptor sets");
    }

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        VkDescriptorImageInfo hdrInfo{};
        hdrInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        hdrInfo.imageView = hdrImage.view();
        hdrInfo.sampler = m_Sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = m_DescriptorSets[i];
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo = &hdrInfo;

        vkUpdateDescriptorSets(
            m_LogicalDevice->handle(),
            1,
            &write,
            0,
            nullptr);
    }
}