#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <cstdint>

#include "LogicalDevice.h"

class SyncObjects
{
public:
    SyncObjects() = default;

    SyncObjects(LogicalDevice& logicalDevice, uint32_t maxFramesInFlight, uint32_t swapChainImageCount);

    ~SyncObjects();

    SyncObjects(const SyncObjects&) = delete;
    SyncObjects& operator=(const SyncObjects&) = delete;

    SyncObjects(SyncObjects&& other) noexcept;
    SyncObjects& operator=(SyncObjects&& other) noexcept;

    VkSemaphore imageAvailable(uint32_t frameIndex) const { return m_ImageAvailableSemaphores[frameIndex]; }
    VkSemaphore renderFinished(uint32_t frameIndex) const { return m_RenderFinishedSemaphores[frameIndex]; }
    VkFence inFlightFence(uint32_t frameIndex) const { return m_InFlightFences[frameIndex]; }

    uint32_t frameCount() const { return static_cast<uint32_t>(m_InFlightFences.size()); }

private:
    void cleanup();
    void create(uint32_t maxFramesInFlight, uint32_t swapChainImageCount);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    std::vector<VkSemaphore> m_ImageAvailableSemaphores;
    std::vector<VkSemaphore> m_RenderFinishedSemaphores;
    std::vector<VkFence> m_InFlightFences;
};
