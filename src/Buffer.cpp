#include "Buffer.h"

#include <cstring>
#include <stdexcept>
#include <utility>

Buffer::Buffer(
    VulkanAllocator& allocator,
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage memoryUsage,
    VmaAllocationCreateFlags allocationFlags)
    : m_Allocator(&allocator),
    m_Size(size)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocationInfo{};
    allocationInfo.usage = memoryUsage;
    allocationInfo.flags = allocationFlags;

    if (vmaCreateBuffer(
        m_Allocator->handle(),
        &bufferInfo,
        &allocationInfo,
        &m_Buffer,
        &m_Allocation,
        nullptr) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create VMA buffer");
    }
}

Buffer::~Buffer()
{
    cleanup();
}

Buffer::Buffer(Buffer&& other) noexcept
{
    *this = std::move(other);
}

Buffer& Buffer::operator=(Buffer&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_Allocator = other.m_Allocator;
        m_Buffer = other.m_Buffer;
        m_Allocation = other.m_Allocation;
        m_Size = other.m_Size;
        m_MappedData = other.m_MappedData;

        other.m_Allocator = nullptr;
        other.m_Buffer = VK_NULL_HANDLE;
        other.m_Allocation = VK_NULL_HANDLE;
        other.m_Size = 0;
        other.m_MappedData = nullptr;
    }

    return *this;
}

void Buffer::cleanup()
{
    if (!m_Allocator)
    {
        return;
    }

    if (m_MappedData)
    {
        vmaUnmapMemory(m_Allocator->handle(), m_Allocation);
        m_MappedData = nullptr;
    }

    if (m_Buffer != VK_NULL_HANDLE)
    {
        vmaDestroyBuffer(
            m_Allocator->handle(),
            m_Buffer,
            m_Allocation);

        m_Buffer = VK_NULL_HANDLE;
        m_Allocation = VK_NULL_HANDLE;
    }
}

void Buffer::map()
{
    if (m_MappedData)
    {
        return;
    }

    if (vmaMapMemory(
        m_Allocator->handle(),
        m_Allocation,
        &m_MappedData) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to map VMA buffer memory");
    }
}

void Buffer::unmap()
{
    if (!m_MappedData)
    {
        return;
    }

    vmaUnmapMemory(m_Allocator->handle(), m_Allocation);
    m_MappedData = nullptr;
}

void Buffer::write(
    const void* data,
    VkDeviceSize size,
    VkDeviceSize offset)
{
    if (!m_MappedData)
    {
        map();
    }

    std::memcpy(
        static_cast<char*>(m_MappedData) + offset,
        data,
        static_cast<size_t>(size));
}