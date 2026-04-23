#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <cstdint>

#include "LogicalDevice.h"
#include "PhysicalDevice.h"

class CommandSystem
{
public:
    CommandSystem() = default;

    CommandSystem(
        LogicalDevice& logicalDevice,
        PhysicalDevice& physicalDevice,
        uint32_t frameCount);

    ~CommandSystem();

    CommandSystem(const CommandSystem&) = delete;
    CommandSystem& operator=(const CommandSystem&) = delete;

    CommandSystem(CommandSystem&& other) noexcept;
    CommandSystem& operator=(CommandSystem&& other) noexcept;

    VkCommandPool pool() const { return m_CommandPool; }
    VkCommandBuffer buffer(uint32_t frameIndex) const { return m_CommandBuffers[frameIndex]; }

    VkCommandBuffer beginSingleTime();
    void endSingleTime(VkCommandBuffer commandBuffer);

private:
    void cleanup();
    void createPool();
    void createBuffers(uint32_t frameCount);

private:
    LogicalDevice* m_LogicalDevice = nullptr;
    PhysicalDevice* m_PhysicalDevice = nullptr;

    VkCommandPool m_CommandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> m_CommandBuffers;
};
