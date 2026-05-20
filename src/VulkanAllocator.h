#pragma once

#include <vk_mem_alloc.h>

#include "PhysicalDevice.h"
#include "LogicalDevice.h"

class VulkanAllocator
{
public:
    VulkanAllocator() = default;

    VulkanAllocator(
        VkInstance instance,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice);

    ~VulkanAllocator();

    VulkanAllocator(const VulkanAllocator&) = delete;
    VulkanAllocator& operator=(const VulkanAllocator&) = delete;

    VulkanAllocator(VulkanAllocator&& other) noexcept;
    VulkanAllocator& operator=(VulkanAllocator&& other) noexcept;

    VmaAllocator handle() const { return m_Allocator; }

private:
    VmaAllocator m_Allocator = VK_NULL_HANDLE;
};