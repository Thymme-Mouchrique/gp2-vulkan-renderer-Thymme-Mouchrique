#include "LightingDescriptorManager.h"

#include <array>
#include <stdexcept>
#include <utility>

LightingDescriptorManager::LightingDescriptorManager(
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
    uint32_t maxFramesInFlight)
    : m_LogicalDevice(&logicalDevice)
{
    createSampler();
    createDescriptorPool(maxFramesInFlight);

    createDescriptorSets(
        descriptorSetLayout,
        albedoImage,
        normalImage,
        materialImage,
        positionImage,
		environmentCubeMap,
		irradianceMap,
        shadowMap,
        shadowSampler,
        shadowMatrixBuffers,
        lightBuffers,
        lightingCameraBuffers,
        maxFramesInFlight);
}

LightingDescriptorManager::~LightingDescriptorManager()
{
    cleanup();
}

LightingDescriptorManager::LightingDescriptorManager(
    LightingDescriptorManager&& other) noexcept
{
    *this = std::move(other);
}

LightingDescriptorManager& LightingDescriptorManager::operator=(
    LightingDescriptorManager&& other) noexcept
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

void LightingDescriptorManager::cleanup()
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

void LightingDescriptorManager::recreate(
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
    uint32_t maxFramesInFlight)
{
    cleanup();

    createSampler();
    createDescriptorPool(maxFramesInFlight);

    createDescriptorSets(
        descriptorSetLayout,
        albedoImage,
        normalImage,
        materialImage,
        positionImage,
        environmentCubeMap,
        irradianceMap,
        shadowMap,
        shadowSampler,
        shadowMatrixBuffers,
        lightBuffers,
        lightingCameraBuffers,
        maxFramesInFlight);
}

void LightingDescriptorManager::createSampler()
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

    if (vkCreateSampler(
        m_LogicalDevice->handle(),
        &samplerInfo,
        nullptr,
        &m_Sampler) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create lighting sampler");
    }
}

void LightingDescriptorManager::createDescriptorPool(uint32_t maxFramesInFlight)
{
    std::array<VkDescriptorPoolSize, 3> poolSizes{};

    poolSizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[0].descriptorCount = maxFramesInFlight * 7;

    poolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSizes[1].descriptorCount = maxFramesInFlight;

    poolSizes[2].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSizes[2].descriptorCount = maxFramesInFlight * 2;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount =
        static_cast<uint32_t>(poolSizes.size());

    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = maxFramesInFlight;

    if (vkCreateDescriptorPool(
        m_LogicalDevice->handle(),
        &poolInfo,
        nullptr,
        &m_DescriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "failed to create lighting descriptor pool");
    }
}
void LightingDescriptorManager::createDescriptorSets(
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
        throw std::runtime_error("failed to allocate lighting descriptor sets");
    }

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        VkDescriptorImageInfo albedoInfo{};
        albedoInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        albedoInfo.imageView = albedoImage.view();
        albedoInfo.sampler = m_Sampler;

        VkDescriptorImageInfo normalInfo{};
        normalInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        normalInfo.imageView = normalImage.view();
        normalInfo.sampler = m_Sampler;

        VkDescriptorImageInfo materialInfo{};
        materialInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        materialInfo.imageView = materialImage.view();
        materialInfo.sampler = m_Sampler;

        VkDescriptorImageInfo positionInfo{};
        positionInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        positionInfo.imageView = positionImage.view();
        positionInfo.sampler = m_Sampler;

        VkDescriptorBufferInfo lightBufferInfo{};
        lightBufferInfo.buffer = lightBuffers[i].handle();
        lightBufferInfo.offset = 0;
        lightBufferInfo.range = lightBuffers[i].size();

        VkDescriptorBufferInfo lightingCameraBufferInfo{};
        lightingCameraBufferInfo.buffer = lightingCameraBuffers[i].handle();
        lightingCameraBufferInfo.offset = 0;
        lightingCameraBufferInfo.range = lightingCameraBuffers[i].size();

        VkDescriptorImageInfo irradianceInfo{};
        irradianceInfo.imageLayout =
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        irradianceInfo.imageView = irradianceMap.view();

        irradianceInfo.sampler = m_Sampler;

        VkDescriptorImageInfo environmentInfo{};
        environmentInfo.imageLayout =
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        environmentInfo.imageView = environmentCubeMap.view();

        environmentInfo.sampler = m_Sampler;

        VkDescriptorImageInfo shadowInfo{};
        shadowInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
        shadowInfo.imageView = shadowMap.view();
        shadowInfo.sampler = shadowSampler;

        VkDescriptorBufferInfo shadowMatrixBufferInfo{};
        shadowMatrixBufferInfo.buffer = shadowMatrixBuffers[i].handle();
        shadowMatrixBufferInfo.offset = 0;
        shadowMatrixBufferInfo.range = shadowMatrixBuffers[i].size();

        std::array<VkWriteDescriptorSet, 10> writes{};

        writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[0].dstSet = m_DescriptorSets[i];
        writes[0].dstBinding = 0;
        writes[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[0].descriptorCount = 1;
        writes[0].pImageInfo = &albedoInfo;

        writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[1].dstSet = m_DescriptorSets[i];
        writes[1].dstBinding = 1;
        writes[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[1].descriptorCount = 1;
        writes[1].pImageInfo = &normalInfo;

        writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[2].dstSet = m_DescriptorSets[i];
        writes[2].dstBinding = 2;
        writes[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[2].descriptorCount = 1;
        writes[2].pImageInfo = &materialInfo;

        writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[3].dstSet = m_DescriptorSets[i];
        writes[3].dstBinding = 3;
        writes[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[3].descriptorCount = 1;
        writes[3].pImageInfo = &positionInfo;

        writes[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[4].dstSet = m_DescriptorSets[i];
        writes[4].dstBinding = 4;
        writes[4].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[4].descriptorCount = 1;
        writes[4].pBufferInfo = &lightBufferInfo;

        writes[5].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[5].dstSet = m_DescriptorSets[i];
        writes[5].dstBinding = 5;
        writes[5].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[5].descriptorCount = 1;
        writes[5].pBufferInfo = &lightingCameraBufferInfo;
        
        writes[6].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[6].dstSet = m_DescriptorSets[i];
        writes[6].dstBinding = 6;
        writes[6].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[6].descriptorCount = 1;
        writes[6].pImageInfo = &environmentInfo;

        writes[7].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[7].dstSet = m_DescriptorSets[i];
        writes[7].dstBinding = 7;
        writes[7].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[7].descriptorCount = 1;
        writes[7].pImageInfo = &irradianceInfo;

        writes[8].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[8].dstSet = m_DescriptorSets[i];
        writes[8].dstBinding = 8;
        writes[8].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[8].descriptorCount = 1;
        writes[8].pImageInfo = &shadowInfo;

        writes[9].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[9].dstSet = m_DescriptorSets[i];
        writes[9].dstBinding = 9;
        writes[9].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[9].descriptorCount = 1;
        writes[9].pBufferInfo = &shadowMatrixBufferInfo;

        vkUpdateDescriptorSets(
            m_LogicalDevice->handle(),
            static_cast<uint32_t>(writes.size()),
            writes.data(),
            0,
            nullptr);
    }

}