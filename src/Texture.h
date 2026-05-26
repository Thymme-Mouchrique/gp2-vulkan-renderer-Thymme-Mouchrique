#pragma once

#include <vulkan/vulkan.h>
#include <string>

#include "PhysicalDevice.h"
#include "LogicalDevice.h"
#include "CommandSystem.h"
#include "Image.h"
#include "VulkanAllocator.h"

class Texture
{
public:
    Texture() = default;

    Texture(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator,
        const std::string& filename,
        VkFormat format = VK_FORMAT_R8G8B8A8_SRGB);

    Texture(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator,
        const unsigned char* pixels,
        int width,
        int height,
        int channels,
        VkFormat format = VK_FORMAT_R8G8B8A8_SRGB);

    ~Texture();

    Image& image() { return m_Image; }
    const Image& image() const { return m_Image; }

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    VkImageView imageView() const { return m_Image.view(); }

    VkSampler sampler() const { return m_Sampler; }

private:
    void cleanup();

    void createTextureImage(const std::string& filename, VkFormat format);
    void createTextureImageFromMemory(
        const unsigned char* pixels,
        int width,
        int height,
        int channels,
        VkFormat format);
    void createHDRTextureImage(const std::string& filename);
    void createTextureSampler();

    uint32_t findMemoryType(
        uint32_t typeFilter,
        VkMemoryPropertyFlags properties) const;

    void createBuffer(
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkBuffer& buffer,
        VkDeviceMemory& bufferMemory);

private:
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;
    CommandSystem* m_CommandSystem = nullptr;
	VulkanAllocator* m_Allocator = nullptr;

    Image m_Image{};

    VkSampler m_Sampler = VK_NULL_HANDLE;

    uint32_t m_Width = 0;
    uint32_t m_Height = 0;
    uint32_t m_MipLevels = 1;
};