#include "CommandSystem.h"

#include <stdexcept>
#include <utility>

CommandSystem::CommandSystem(
    LogicalDevice& logicalDevice,
    PhysicalDevice& physicalDevice,
    uint32_t frameCount)
    : m_LogicalDevice(&logicalDevice),
    m_PhysicalDevice(&physicalDevice)
{
    createPool();
    createBuffers(frameCount);
}

CommandSystem::~CommandSystem()
{
    cleanup();
}

CommandSystem::CommandSystem(CommandSystem&& other) noexcept
{
    *this = std::move(other);
}

CommandSystem& CommandSystem::operator=(CommandSystem&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_PhysicalDevice = other.m_PhysicalDevice;
        m_CommandPool = other.m_CommandPool;
        m_CommandBuffers = std::move(other.m_CommandBuffers);

        other.m_LogicalDevice = nullptr;
        other.m_PhysicalDevice = nullptr;
        other.m_CommandPool = VK_NULL_HANDLE;
    }

    return *this;
}

void CommandSystem::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    if (m_CommandPool != VK_NULL_HANDLE)
    {
        vkDestroyCommandPool(m_LogicalDevice->handle(), m_CommandPool, nullptr);
        m_CommandPool = VK_NULL_HANDLE;
    }

    m_CommandBuffers.clear();
}

void CommandSystem::createPool()
{
    QueueFamilyIndices indices = m_PhysicalDevice->queueFamilies();

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = indices.graphicsFamily.value();

    if (vkCreateCommandPool(
        m_LogicalDevice->handle(),
        &poolInfo,
        nullptr,
        &m_CommandPool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create command pool");
    }
}

void CommandSystem::createBuffers(uint32_t frameCount)
{
    m_CommandBuffers.resize(frameCount);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_CommandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = frameCount;

    if (vkAllocateCommandBuffers(
        m_LogicalDevice->handle(),
        &allocInfo,
        m_CommandBuffers.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate command buffers");
    }
}

VkCommandBuffer CommandSystem::beginSingleTime()
{
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_CommandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer{};

    vkAllocateCommandBuffers(
        m_LogicalDevice->handle(),
        &allocInfo,
        &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    return commandBuffer;
}

void CommandSystem::endSingleTime(VkCommandBuffer commandBuffer)
{
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(
        m_LogicalDevice->graphicsQueue(),
        1,
        &submitInfo,
        VK_NULL_HANDLE);

    vkQueueWaitIdle(m_LogicalDevice->graphicsQueue());

    vkFreeCommandBuffers(
        m_LogicalDevice->handle(),
        m_CommandPool,
        1,
        &commandBuffer);
}
