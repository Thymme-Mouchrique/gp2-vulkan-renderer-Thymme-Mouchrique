#include "Texture.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

Texture::Texture(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator,
    const std::string& filename,
    VkFormat format)
    : m_PhysicalDevice(&physicalDevice),
    m_LogicalDevice(&logicalDevice),
    m_CommandSystem(&commandSystem),
    m_Allocator(&allocator)
{

    const bool isHDR = filename.ends_with(".hdr");

    if (isHDR)
    {
        createHDRTextureImage(filename);
    }
    else
    {
        createTextureImage(filename, format);
    }

    createTextureSampler();
}

Texture::Texture(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator,
    const unsigned char* pixels,
    int width,
    int height,
    int channels,
    VkFormat format)
    : m_PhysicalDevice(&physicalDevice),
    m_LogicalDevice(&logicalDevice),
    m_CommandSystem(&commandSystem),
    m_Allocator(&allocator)
{
    createTextureImageFromMemory(pixels, width, height, channels, format);
    createTextureSampler();
}

Texture::~Texture()
{
    cleanup();
}

Texture::Texture(Texture&& other) noexcept
{
    *this = std::move(other);
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_PhysicalDevice = other.m_PhysicalDevice;
        m_LogicalDevice = other.m_LogicalDevice;
        m_CommandSystem = other.m_CommandSystem;

        m_Image = std::move(other.m_Image);

        m_Sampler = other.m_Sampler;
        m_Width = other.m_Width;
        m_Height = other.m_Height;
        m_MipLevels = other.m_MipLevels;
        m_Allocator = other.m_Allocator;

        other.m_PhysicalDevice = nullptr;
        other.m_LogicalDevice = nullptr;
        other.m_CommandSystem = nullptr;
        other.m_Sampler = VK_NULL_HANDLE;
        other.m_Width = 0;
        other.m_Height = 0;
        other.m_MipLevels = 1;
    }

    return *this;
}

void Texture::cleanup()
{
    if (m_LogicalDevice && m_Sampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(m_LogicalDevice->handle(), m_Sampler, nullptr);
        m_Sampler = VK_NULL_HANDLE;
    }
}

void Texture::createTextureImage(
    const std::string& filename,
    VkFormat format)
{
    int texWidth = 0;
    int texHeight = 0;
    int texChannels = 0;

    stbi_uc* pixels = stbi_load(
        filename.c_str(),
        &texWidth,
        &texHeight,
        &texChannels,
        STBI_rgb_alpha);

    if (!pixels)
    {
        throw std::runtime_error("failed to load texture image: " + filename);
    }

    createTextureImageFromMemory(pixels, texWidth, texHeight, 4, format);

    stbi_image_free(pixels);
}

void Texture::createTextureImageFromMemory(
    const unsigned char* pixels,
    int texWidth,
    int texHeight,
    int texChannels,
    VkFormat format)
{
    std::vector<unsigned char> rgba;
    const unsigned char* src = pixels;

    if (texChannels == 4)
    {
        src = pixels;
    }
    else if (texChannels == 3)
    {
        rgba.resize(static_cast<size_t>(texWidth) * texHeight * 4);

        for (int i = 0; i < texWidth * texHeight; ++i)
        {
            rgba[i * 4 + 0] = pixels[i * 3 + 0];
            rgba[i * 4 + 1] = pixels[i * 3 + 1];
            rgba[i * 4 + 2] = pixels[i * 3 + 2];
            rgba[i * 4 + 3] = 255;
        }

        src = rgba.data();
    }
    else if (texChannels == 1)
    {
        rgba.resize(static_cast<size_t>(texWidth) * texHeight * 4);

        for (int i = 0; i < texWidth * texHeight; ++i)
        {
            const unsigned char v = pixels[i];

            rgba[i * 4 + 0] = v;
            rgba[i * 4 + 1] = v;
            rgba[i * 4 + 2] = v;
            rgba[i * 4 + 3] = 255;
        }

        src = rgba.data();
    }
    else
    {
        throw std::runtime_error("unsupported texture channel count");
    }

    VkDeviceSize imageSize =
        static_cast<VkDeviceSize>(texWidth) *
        static_cast<VkDeviceSize>(texHeight) *
        4;

    m_Width = static_cast<uint32_t>(texWidth);
    m_Height = static_cast<uint32_t>(texHeight);

    m_MipLevels =
        static_cast<uint32_t>(
            std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;

    createBuffer(
        imageSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer,
        stagingBufferMemory);

    void* data = nullptr;
    vkMapMemory(
        m_LogicalDevice->handle(),
        stagingBufferMemory,
        0,
        imageSize,
        0,
        &data);

    std::memcpy(data, src, static_cast<size_t>(imageSize));

    vkUnmapMemory(m_LogicalDevice->handle(), stagingBufferMemory);

    m_Image = Image(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        m_Width,
        m_Height,
        format,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
        VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        m_MipLevels);

    VkCommandBuffer commandBuffer = m_CommandSystem->beginSingleTime();

    m_Image.transitionLayout(
        commandBuffer,
        format,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        m_MipLevels);

    m_Image.copyBufferToImage(
        commandBuffer,
        stagingBuffer,
        m_Width,
        m_Height);

    m_Image.generateMipmaps(
        commandBuffer,
        format,
        texWidth,
        texHeight,
        m_MipLevels);

    m_CommandSystem->endSingleTime(commandBuffer);

    vkDestroyBuffer(m_LogicalDevice->handle(), stagingBuffer, nullptr);
    vkFreeMemory(m_LogicalDevice->handle(), stagingBufferMemory, nullptr);
}
void Texture::createHDRTextureImage(const std::string& filename)
{
    int texWidth = 0;
    int texHeight = 0;
    int texChannels = 0;

    float* pixels = stbi_loadf(
        filename.c_str(),
        &texWidth,
        &texHeight,
        &texChannels,
        STBI_rgb_alpha);

    if (!pixels)
    {
        throw std::runtime_error(
            "failed to load HDR image: " + filename);
    }

    VkDeviceSize imageSize =
        static_cast<VkDeviceSize>(texWidth) *
        static_cast<VkDeviceSize>(texHeight) *
        4 *
        sizeof(float);

    m_Width = static_cast<uint32_t>(texWidth);
    m_Height = static_cast<uint32_t>(texHeight);
    m_MipLevels = 1;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;

    createBuffer(
        imageSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer,
        stagingBufferMemory);

    void* data = nullptr;

    vkMapMemory(
        m_LogicalDevice->handle(),
        stagingBufferMemory,
        0,
        imageSize,
        0,
        &data);

    memcpy(data, pixels, static_cast<size_t>(imageSize));

    vkUnmapMemory(m_LogicalDevice->handle(), stagingBufferMemory);

    stbi_image_free(pixels);

    m_Image = Image(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        m_Width,
        m_Height,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    VkCommandBuffer commandBuffer =
        m_CommandSystem->beginSingleTime();

    m_Image.transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1);

    m_Image.copyBufferToImage(
        commandBuffer,
        stagingBuffer,
        m_Width,
        m_Height);

    m_Image.transitionLayout(
        commandBuffer,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1);

    m_CommandSystem->endSingleTime(commandBuffer);

    vkDestroyBuffer(
        m_LogicalDevice->handle(),
        stagingBuffer,
        nullptr);

    vkFreeMemory(
        m_LogicalDevice->handle(),
        stagingBufferMemory,
        nullptr);
}
void Texture::createTextureSampler()
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(
        m_PhysicalDevice->handle(),
        &properties);

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;

    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;

    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;

    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = std::min(16.0f, properties.limits.maxSamplerAnisotropy);

    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;

    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;

    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.minLod = 0.0f;

    samplerInfo.maxLod = static_cast<float>(m_MipLevels - 1);

    samplerInfo.mipLodBias = 0.0f;

    if (vkCreateSampler(
        m_LogicalDevice->handle(),
        &samplerInfo,
        nullptr,
        &m_Sampler) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create texture sampler");
    }
}

uint32_t Texture::findMemoryType(
    uint32_t typeFilter,
    VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memProperties{};
    vkGetPhysicalDeviceMemoryProperties(
        m_PhysicalDevice->handle(),
        &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; ++i)
    {
        if ((typeFilter & (1u << i)) &&
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
        {
            return i;
        }
    }

    throw std::runtime_error("failed to find suitable memory type");
}

void Texture::createBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties,
    VkBuffer& buffer,
    VkDeviceMemory& bufferMemory)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(
        m_LogicalDevice->handle(),
        &bufferInfo,
        nullptr,
        &buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create buffer");
    }

    VkMemoryRequirements memRequirements{};
    vkGetBufferMemoryRequirements(
        m_LogicalDevice->handle(),
        buffer,
        &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex =
        findMemoryType(memRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(
        m_LogicalDevice->handle(),
        &allocInfo,
        nullptr,
        &bufferMemory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate buffer memory");
    }

    vkBindBufferMemory(
        m_LogicalDevice->handle(),
        buffer,
        bufferMemory,
        0);
}