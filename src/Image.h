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
        uint32_t mipLevels);

    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    VkImage handle() const { return m_Image; }
    VkImageView view() const { return m_ImageView; }

    void transitionLayout(
        VkCommandBuffer commandBuffer,
        VkFormat format,
        VkImageLayout oldLayout,
        VkImageLayout newLayout,
        uint32_t mipLevels);

    void copyBufferToImage(
        VkCommandBuffer commandBuffer,
        VkBuffer buffer,
        uint32_t width,
        uint32_t height);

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
};