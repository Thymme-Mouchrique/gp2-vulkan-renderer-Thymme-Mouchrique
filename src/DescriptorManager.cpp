#include "DescriptorManager.h"

#include <array>
#include <stdexcept>
#include <utility>

DescriptorManager::DescriptorManager(
    LogicalDevice& logicalDevice,
    VkDescriptorSetLayout descriptorSetLayout,
    const std::vector<Buffer>& uniformBuffers,
    const std::vector<Texture*>& textures,
    uint32_t maxFramesInFlight)
    : m_LogicalDevice(&logicalDevice)
{
    createDescriptorPool(maxFramesInFlight);
    createDescriptorSets(descriptorSetLayout, uniformBuffers, textures, maxFramesInFlight);
}

DescriptorManager::~DescriptorManager()
{
    cleanup();
}

DescriptorManager::DescriptorManager(DescriptorManager&& other) noexcept
{
    *this = std::move(other);
}

DescriptorManager& DescriptorManager::operator=(DescriptorManager&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_DescriptorPool = other.m_DescriptorPool;
        m_DescriptorSets = std::move(other.m_DescriptorSets);

        other.m_LogicalDevice = nullptr;
        other.m_DescriptorPool = VK_NULL_HANDLE;
    }

    return *this;
}

void DescriptorManager::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    if (m_DescriptorPool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(m_LogicalDevice->handle(), m_DescriptorPool, nullptr);
        m_DescriptorPool = VK_NULL_HANDLE;
    }

    m_DescriptorSets.clear();
}

void DescriptorManager::recreate(
    VkDescriptorSetLayout descriptorSetLayout,
    const std::vector<Buffer>& uniformBuffers,
    const std::vector<Texture*>& textures,
    uint32_t maxFramesInFlight)
{
    cleanup();

    createDescriptorPool(maxFramesInFlight);
    createDescriptorSets(descriptorSetLayout, uniformBuffers, textures, maxFramesInFlight);
}

void DescriptorManager::createDescriptorPool(uint32_t maxFramesInFlight)
{
    std::array<VkDescriptorPoolSize, 2> poolSizes{};

    poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSizes[0].descriptorCount = maxFramesInFlight;

    poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[1].descriptorCount = maxFramesInFlight * MAX_TEXTURES;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = maxFramesInFlight;

    if (vkCreateDescriptorPool(m_LogicalDevice->handle(), &poolInfo, nullptr, &m_DescriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create descriptor pool");
    }
}

void DescriptorManager::createDescriptorSets(
    VkDescriptorSetLayout descriptorSetLayout,
    const std::vector<Buffer>& uniformBuffers,
    const std::vector<Texture*>& textures,
    uint32_t maxFramesInFlight)
{
    if (textures.empty())
    {
        throw std::runtime_error("DescriptorManager needs at least one texture");
    }

    if (textures.size() > MAX_TEXTURES)
    {
        throw std::runtime_error("too many textures for descriptor array");
    }

    std::vector<VkDescriptorSetLayout> layouts(maxFramesInFlight, descriptorSetLayout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = m_DescriptorPool;
    allocInfo.descriptorSetCount = maxFramesInFlight;
    allocInfo.pSetLayouts = layouts.data();

    m_DescriptorSets.resize(maxFramesInFlight);

    if (vkAllocateDescriptorSets(m_LogicalDevice->handle(), &allocInfo, m_DescriptorSets.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate descriptor sets");
    }

    std::vector<VkDescriptorImageInfo> imageInfos(MAX_TEXTURES);

    for (uint32_t textureIndex = 0; textureIndex < MAX_TEXTURES; textureIndex++)
    {
        Texture* texture = textures[textureIndex < textures.size() ? textureIndex : 0];

        imageInfos[textureIndex].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfos[textureIndex].imageView = texture->imageView();
        imageInfos[textureIndex].sampler = texture->sampler();
    }

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = uniformBuffers[i].handle();
        bufferInfo.offset = 0;
        bufferInfo.range = uniformBuffers[i].size();

        std::array<VkWriteDescriptorSet, 2> descriptorWrites{};

        descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[0].dstSet = m_DescriptorSets[i];
        descriptorWrites[0].dstBinding = 0;
        descriptorWrites[0].dstArrayElement = 0;
        descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrites[0].descriptorCount = 1;
        descriptorWrites[0].pBufferInfo = &bufferInfo;

        descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[1].dstSet = m_DescriptorSets[i];
        descriptorWrites[1].dstBinding = 1;
        descriptorWrites[1].dstArrayElement = 0;
        descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[1].descriptorCount = MAX_TEXTURES;
        descriptorWrites[1].pImageInfo = imageInfos.data();

        vkUpdateDescriptorSets(
            m_LogicalDevice->handle(),
            static_cast<uint32_t>(descriptorWrites.size()),
            descriptorWrites.data(),
            0,
            nullptr);
    }
}
