#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <optional>

struct QueueFamilyIndices 
{
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() const {
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

struct SwapChainSupportDetails 
{
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

class PhysicalDevice {
public:
    PhysicalDevice();
    PhysicalDevice(VkInstance instance, VkSurfaceKHR surface);

    VkPhysicalDevice handle() const { return m_Device; }
    QueueFamilyIndices queueFamilies() const { return m_QueueFamilies; }
    SwapChainSupportDetails querySwapChainSupport() const;
    QueueFamilyIndices queueFamilies() const;

private:
    VkPhysicalDevice m_Device = VK_NULL_HANDLE;
    QueueFamilyIndices m_QueueFamilies;

    VkInstance m_Instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;

    void pick(VkInstance instance, VkSurfaceKHR surface);
    bool isSuitable(VkPhysicalDevice device, VkSurfaceKHR surface);
    bool checkDeviceExtensionSupport(VkPhysicalDevice device);

    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface);
    SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface) const;
};
 