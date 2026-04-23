#pragma once
#include <vulkan/vulkan.h>
#include "PhysicalDevice.h"

#include <set>
#include <stdexcept>
#include <vector>
#include "VulkanGlobals.h"

class LogicalDevice {
public:
    LogicalDevice() = default;
    LogicalDevice(
        const PhysicalDevice& physicalDevice,
        const std::vector<const char*>& deviceExtensions,
        bool enableValidationLayers
    );

    ~LogicalDevice();

    LogicalDevice(const LogicalDevice&) = delete;
    LogicalDevice& operator=(const LogicalDevice&) = delete;
    LogicalDevice(LogicalDevice&& other) noexcept;
    LogicalDevice& operator=(LogicalDevice&& other) noexcept;

    VkDevice handle() const { return m_Device; }
    VkQueue graphicsQueue() const { return m_GraphicsQueue; }
    VkQueue presentQueue() const { return m_PresentQueue; }
    QueueFamilyIndices queueFamilies() const { return m_QueueFamilies; }

private:
    VkDevice m_Device = VK_NULL_HANDLE;
    VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
    VkQueue m_PresentQueue = VK_NULL_HANDLE;

    QueueFamilyIndices m_QueueFamilies;
};
