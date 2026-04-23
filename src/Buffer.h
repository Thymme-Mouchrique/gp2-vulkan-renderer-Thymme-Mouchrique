#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>

#include "PhysicalDevice.h"
#include "LogicalDevice.h"

class Buffer
{
public:
    Buffer() = default;

    Buffer(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties);

    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    VkBuffer handle() const { return m_Buffer; }
    VkDeviceMemory memory() const { return m_Memory; }
    VkDeviceSize size() const { return m_Size; }

    void map();
    void unmap();

    void write(const void* data, VkDeviceSize size, VkDeviceSize offset = 0);

    void* mappedData() const { return m_MappedData; }

private:
    void cleanup();
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;

private:
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;

    VkBuffer m_Buffer = VK_NULL_HANDLE;
    VkDeviceMemory m_Memory = VK_NULL_HANDLE;
    VkDeviceSize m_Size = 0;

    void* m_MappedData = nullptr;
};
