#include "Buffer.h"

#include <cstring>
#include <stdexcept>
#include <utility>

Buffer::Buffer(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties)
    : m_PhysicalDevice(&physicalDevice),
    m_LogicalDevice(&logicalDevice),
    m_Size(size)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(m_LogicalDevice->handle(), &bufferInfo, nullptr, &m_Buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create buffer");
    }

    VkMemoryRequirements memRequirements{};
    vkGetBufferMemoryRequirements(m_LogicalDevice->handle(), m_Buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(m_LogicalDevice->handle(), &allocInfo, nullptr, &m_Memory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate buffer memory");
    }

    vkBindBufferMemory(m_LogicalDevice->handle(), m_Buffer, m_Memory, 0);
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

        m_PhysicalDevice = other.m_PhysicalDevice;
        m_LogicalDevice = other.m_LogicalDevice;
        m_Buffer = other.m_Buffer;
        m_Memory = other.m_Memory;
        m_Size = other.m_Size;
        m_MappedData = other.m_MappedData;

        other.m_PhysicalDevice = nullptr;
        other.m_LogicalDevice = nullptr;
        other.m_Buffer = VK_NULL_HANDLE;
        other.m_Memory = VK_NULL_HANDLE;
        other.m_Size = 0;
        other.m_MappedData = nullptr;
    }

    return *this;
}

void Buffer::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    if (m_MappedData)
    {
        vkUnmapMemory(m_LogicalDevice->handle(), m_Memory);
        m_MappedData = nullptr;
    }

    if (m_Buffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(m_LogicalDevice->handle(), m_Buffer, nullptr);
        m_Buffer = VK_NULL_HANDLE;
    }

    if (m_Memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(m_LogicalDevice->handle(), m_Memory, nullptr);
        m_Memory = VK_NULL_HANDLE;
    }
}

uint32_t Buffer::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memProperties{};
    vkGetPhysicalDeviceMemoryProperties(m_PhysicalDevice->handle(), &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
    {
        if ((typeFilter & (1u << i)) &&
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
        {
            return i;
        }
    }
    throw std::runtime_error("failed to find suitable buffer memory type");
}

void Buffer::map()
{
    if (m_MappedData)
    {
        return;
    }

    if (vkMapMemory(m_LogicalDevice->handle(), m_Memory, 0, m_Size, 0, &m_MappedData) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to map buffer memory");
    }
}

void Buffer::unmap()
{
    if (!m_MappedData)
    {
        return;

    }

    vkUnmapMemory(m_LogicalDevice->handle(), m_Memory);
    m_MappedData = nullptr;
}

// is this ok???? memcpy scares me...
void Buffer::write(const void* data, VkDeviceSize size, VkDeviceSize offset)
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
