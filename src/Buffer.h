#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

#include <cstdint>

#include "VulkanAllocator.h"

class Buffer
{
public:
    Buffer() = default;

    Buffer(
        VulkanAllocator& allocator,
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VmaMemoryUsage memoryUsage,
        VmaAllocationCreateFlags allocationFlags = 0);

    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    VkBuffer handle() const { return m_Buffer; }
    VkDeviceSize size() const { return m_Size; }

    void map();
    void unmap();

    void write(
        const void* data,
        VkDeviceSize size,
        VkDeviceSize offset = 0);

    void* mappedData() const { return m_MappedData; }

private:
    void cleanup();

private:
    VulkanAllocator* m_Allocator = nullptr;

    VkBuffer m_Buffer = VK_NULL_HANDLE;
    VmaAllocation m_Allocation = VK_NULL_HANDLE;

    VkDeviceSize m_Size = 0;
    void* m_MappedData = nullptr;
};