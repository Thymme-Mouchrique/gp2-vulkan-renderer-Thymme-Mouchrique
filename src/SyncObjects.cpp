#include "SyncObjects.h"

#include <stdexcept>
#include <utility>

SyncObjects::SyncObjects(LogicalDevice& logicalDevice, uint32_t maxFramesInFlight, uint32_t swapChainImageCount)
    : m_LogicalDevice(&logicalDevice)
{
    create(maxFramesInFlight, swapChainImageCount);
}

SyncObjects::~SyncObjects()
{
    cleanup();
}

SyncObjects::SyncObjects(SyncObjects&& other) noexcept
{
    *this = std::move(other);
}

SyncObjects& SyncObjects::operator=(SyncObjects&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_ImageAvailableSemaphores = std::move(other.m_ImageAvailableSemaphores);
        m_RenderFinishedSemaphores = std::move(other.m_RenderFinishedSemaphores);
        m_InFlightFences = std::move(other.m_InFlightFences);

        other.m_LogicalDevice = nullptr;
    }

    return *this;
}

void SyncObjects::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    for (VkSemaphore semaphore : m_RenderFinishedSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE)
        {
            vkDestroySemaphore(m_LogicalDevice->handle(), semaphore, nullptr);
        }
    }

    for (VkSemaphore semaphore : m_ImageAvailableSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE)
        {
            vkDestroySemaphore(m_LogicalDevice->handle(), semaphore, nullptr);
        }
    }

    for (VkFence fence : m_InFlightFences)
    {
        if (fence != VK_NULL_HANDLE)
        {
            vkDestroyFence(m_LogicalDevice->handle(), fence, nullptr);
        }
    }

    m_RenderFinishedSemaphores.clear();
    m_ImageAvailableSemaphores.clear();
    m_InFlightFences.clear();
}

void SyncObjects::create(uint32_t maxFramesInFlight, uint32_t swapChainImageCount)
{
    m_ImageAvailableSemaphores.resize(maxFramesInFlight);
    m_RenderFinishedSemaphores.resize(swapChainImageCount);
    m_InFlightFences.resize(maxFramesInFlight);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        if (vkCreateSemaphore(m_LogicalDevice->handle(), &semaphoreInfo, nullptr, &m_ImageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateFence(m_LogicalDevice->handle(), &fenceInfo, nullptr, &m_InFlightFences[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create frame sync objects");
        }
    }

    for (uint32_t i = 0; i < swapChainImageCount; i++)
    {
        if (vkCreateSemaphore(m_LogicalDevice->handle(), &semaphoreInfo, nullptr, &m_RenderFinishedSemaphores[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create render finished semaphores");
        }
    }
}