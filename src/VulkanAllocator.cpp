#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#include "VulkanAllocator.h"

#include <stdexcept>

VulkanAllocator::VulkanAllocator(
    VkInstance instance,
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice)
{
    VmaAllocatorCreateInfo allocatorInfo{};
    allocatorInfo.instance = instance;
    allocatorInfo.physicalDevice = physicalDevice.handle();
    allocatorInfo.device = logicalDevice.handle();
    allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_3;

    if (vmaCreateAllocator(&allocatorInfo, &m_Allocator) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create VMA allocator");
    }
}

VulkanAllocator::~VulkanAllocator()
{
    if (m_Allocator != VK_NULL_HANDLE)
    {
        vmaDestroyAllocator(m_Allocator);
    }
}

VulkanAllocator::VulkanAllocator(VulkanAllocator&& other) noexcept
{
    *this = std::move(other);
}

VulkanAllocator& VulkanAllocator::operator=(VulkanAllocator&& other) noexcept
{
    if (this != &other)
    {
        if (m_Allocator != VK_NULL_HANDLE)
        {
            vmaDestroyAllocator(m_Allocator);
        }


        m_Allocator = other.m_Allocator;

        other.m_Allocator = VK_NULL_HANDLE;
    }


    return *this;
}