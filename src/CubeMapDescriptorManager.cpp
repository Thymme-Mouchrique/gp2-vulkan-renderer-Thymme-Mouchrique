#include "CubeMapDescriptorManager.h"

#include <stdexcept>
#include <utility>

CubeMapDescriptorManager::CubeMapDescriptorManager(
    LogicalDevice& logicalDevice,
    VkDescriptorSetLayout descriptorSetLayout,
    Texture& sourceTexture)
    : m_LogicalDevice(&logicalDevice)
{
    createSampler();
    createDescriptorPool();
    createDescriptorSet(descriptorSetLayout, sourceTexture);
}

CubeMapDescriptorManager::~CubeMapDescriptorManager()
{
    cleanup();
}

CubeMapDescriptorManager::CubeMapDescriptorManager(
    CubeMapDescriptorManager&& other) noexcept
{
    *this = std::move(other);
}

CubeMapDescriptorManager& CubeMapDescriptorManager::operator=(
    CubeMapDescriptorManager&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_Sampler = other.m_Sampler;
        m_DescriptorPool = other.m_DescriptorPool;
        m_DescriptorSet = other.m_DescriptorSet;

        other.m_LogicalDevice = nullptr;
        other.m_Sampler = VK_NULL_HANDLE;
        other.m_DescriptorPool = VK_NULL_HANDLE;
        other.m_DescriptorSet = VK_NULL_HANDLE;
    }

    return *this;
}

void CubeMapDescriptorManager::cleanup()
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

    m_DescriptorSet = VK_NULL_HANDLE;
}

void CubeMapDescriptorManager::createSampler()
{
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;

    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;

    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;

    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;

    samplerInfo.unnormalizedCoordinates = VK_FALSE;

    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;

    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 1.0f;
    samplerInfo.mipLodBias = 0.0f;

    if (vkCreateSampler(
        m_LogicalDevice->handle(),
        &samplerInfo,
        nullptr,
        &m_Sampler) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to create cubemap descriptor sampler");
    }
}

void CubeMapDescriptorManager::createDescriptorPool()
{
    VkDescriptorPoolSize poolSize{};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 1;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = 1;

    if (vkCreateDescriptorPool(
        m_LogicalDevice->handle(),
        &poolInfo,
        nullptr,
        &m_DescriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to create cubemap descriptor pool");
    }
}

void CubeMapDescriptorManager::createDescriptorSet(
    VkDescriptorSetLayout descriptorSetLayout,
    Texture& sourceTexture)
{
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = m_DescriptorPool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &descriptorSetLayout;

    if (vkAllocateDescriptorSets(
        m_LogicalDevice->handle(),
        &allocInfo,
        &m_DescriptorSet) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to allocate cubemap descriptor set");
    }

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = sourceTexture.imageView();
    imageInfo.sampler = m_Sampler;

    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = m_DescriptorSet;
    write.dstBinding = 0;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo = &imageInfo;

    vkUpdateDescriptorSets(
        m_LogicalDevice->handle(),
        1,
        &write,
        0,
        nullptr);
}