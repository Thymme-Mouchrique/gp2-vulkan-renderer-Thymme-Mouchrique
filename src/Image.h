#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>

#include "PhysicalDevice.h"
#include "LogicalDevice.h"

class Image
{
public:
    Image() = default;

    Image(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkCommandPool commandPool,
        uint32_t width,
        uint32_t height,
        VkFormat format,
        VkImageTiling tiling,
        VkImageUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkImageAspectFlags aspectFlags,
        uint32_t mipLevels);

    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    VkImage handle() const { return m_Image; }
    VkImageView view() const { return m_ImageView; }

    void transitionLayout(
        VkFormat format,
        VkImageLayout oldLayout,
        VkImageLayout newLayout,
        uint32_t mipLevels);

    void copyBufferToImage(
        VkBuffer buffer,
        uint32_t width,
        uint32_t height);

    void generateMipmaps(
        VkFormat imageFormat,
        int32_t texWidth,
        int32_t texHeight,
        uint32_t mipLevels);

private:
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;

    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

private:
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;
    VkCommandPool m_CommandPool = VK_NULL_HANDLE;

    VkImage m_Image = VK_NULL_HANDLE;
    VkDeviceMemory m_ImageMemory = VK_NULL_HANDLE;
    VkImageView m_ImageView = VK_NULL_HANDLE;
};