#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
#include <cstdint>

#include "PhysicalDevice.h"
#include "LogicalDevice.h"
#include "VulkanAllocator.h"

class Image
{
public:
    Image() = default;

    Image(
        VulkanAllocator& allocator,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        uint32_t width,
        uint32_t height,
        VkFormat format,
        VkImageTiling tiling,
        VkImageUsageFlags usage,
        VmaMemoryUsage memoryUsage,
        VkImageAspectFlags aspectFlags,
        uint32_t mipLevels,
        uint32_t layerCount = 1,
        VkImageViewType viewType = VK_IMAGE_VIEW_TYPE_2D,
        VkImageCreateFlags flags = 0);

    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    VkImage handle() const { return m_Image; }
    VkImageView view() const { return m_ImageView; }

    VkFormat format() const { return m_Format; }
    uint32_t width() const { return m_Width; }
    uint32_t height() const { return m_Height; }
    uint32_t mipLevels() const { return m_MipLevels; }
    uint32_t layerCount() const { return m_LayerCount; }

    VkImageView createLayerView(
        uint32_t layer,
        uint32_t mipLevel = 0,
        VkImageAspectFlags aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT) const;

    void transitionLayout(
        VkCommandBuffer commandBuffer,
        VkFormat format,
        VkImageLayout oldLayout,
        VkImageLayout newLayout,
        uint32_t mipLevels);

    void transitionLayout(
        VkCommandBuffer commandBuffer,
        VkFormat format,
        VkImageLayout oldLayout,
        VkImageLayout newLayout,
        uint32_t mipLevels,
        uint32_t layerCount);

    void copyBufferToImage(
        VkCommandBuffer commandBuffer,
        VkBuffer buffer,
        uint32_t width,
        uint32_t height);

    void copyBufferToImage(
        VkCommandBuffer commandBuffer,
        VkBuffer buffer,
        uint32_t width,
        uint32_t height,
        uint32_t layerCount);

    void generateMipmaps(
        VkCommandBuffer commandBuffer,
        VkFormat imageFormat,
        int32_t texWidth,
        int32_t texHeight,
        uint32_t mipLevels);

private:
    void cleanup();

private:
    VulkanAllocator* m_Allocator = nullptr;
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;

    VkImage m_Image = VK_NULL_HANDLE;
    VmaAllocation m_Allocation = VK_NULL_HANDLE;
    VkImageView m_ImageView = VK_NULL_HANDLE;

    VkFormat m_Format = VK_FORMAT_UNDEFINED;
    uint32_t m_Width = 0;
    uint32_t m_Height = 0;
    uint32_t m_MipLevels = 1;
    uint32_t m_LayerCount = 1;
};