#include "PhysicalDevice.h"
#include <GLFW/glfw3.h>
#include <vector>
#include <set>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include "VulkanGlobals.h"


PhysicalDevice::PhysicalDevice()
    : m_Instance(VK_NULL_HANDLE),
    m_Surface(VK_NULL_HANDLE),
    m_Device(VK_NULL_HANDLE)
{
}

PhysicalDevice::PhysicalDevice(VkInstance instance, VkSurfaceKHR surface)
    : m_Instance(instance), m_Surface(surface)
{
    pick(instance, surface);
}

void PhysicalDevice::pick(VkInstance instance, VkSurfaceKHR surface)
{
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

    if (deviceCount == 0)
    {
        throw std::runtime_error("failed to find GPUs with Vulkan support!");
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

    VkPhysicalDevice fallbackDevice = VK_NULL_HANDLE;

    for (const auto& device : devices)
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);

        std::cout << "Found GPU: "
            << properties.deviceName
            << std::endl;

        std::cout << "maxPerStageDescriptorSamplers: "
            << properties.limits.maxPerStageDescriptorSamplers
            << std::endl;

        if (!isSuitable(device, surface))
        {
            continue;
        }

        if (fallbackDevice == VK_NULL_HANDLE)
        {
            fallbackDevice = device;
        }

        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU &&
            std::string(properties.deviceName).find("NVIDIA") != std::string::npos)
        {
            m_Device = device;
            m_QueueFamilies = findQueueFamilies(device, surface);

            std::cout << "Selected GPU: "
                << properties.deviceName
                << std::endl;

            return;
        }
    }

    if (fallbackDevice != VK_NULL_HANDLE)
    {
        m_Device = fallbackDevice;
        m_QueueFamilies = findQueueFamilies(fallbackDevice, surface);

        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(m_Device, &properties);

        std::cout << "Selected fallback GPU: "
            << properties.deviceName
            << std::endl;

        return;
    }

    throw std::runtime_error("failed to find a suitable GPU!");
}
bool PhysicalDevice::isSuitable(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    QueueFamilyIndices indices = findQueueFamilies(device, surface);

    const bool extensionsSupported = checkDeviceExtensionSupport(device);

    bool swapChainAdequate = false;
    if (extensionsSupported) {
        const SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device, surface);

        swapChainAdequate = !swapChainSupport.formats.empty() &&
            !swapChainSupport.presentModes.empty();
    }

    return indices.isComplete() && extensionsSupported && swapChainAdequate;
}


bool PhysicalDevice::checkDeviceExtensionSupport(VkPhysicalDevice device)
{
    uint32_t extensionCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    std::set<std::string> required(deviceExtensions.begin(), deviceExtensions.end());

    for (const auto& ext : availableExtensions) {
        required.erase(ext.extensionName);
    }

    return required.empty();
}

QueueFamilyIndices PhysicalDevice::findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface)
{
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    uint32_t i = 0;
    for (const auto& queueFamily : queueFamilies) {
        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            indices.graphicsFamily = i;
        }

        VkBool32 presentSupport = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);

        if (presentSupport) {
            indices.presentFamily = i;
        }

        if (indices.isComplete()) {
            break;
        }

        ++i;
    }

    return indices;
}

SwapChainSupportDetails PhysicalDevice::querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface) const
{
    SwapChainSupportDetails details;

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

    if (formatCount != 0) {
        details.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
    }

    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

    if (presentModeCount != 0) {
        details.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
    }

    return details;
}
SwapChainSupportDetails PhysicalDevice::querySwapChainSupport() const
{
    return querySwapChainSupport(m_Device, m_Surface);
}
QueueFamilyIndices PhysicalDevice::queueFamilies() const 
{
    return m_QueueFamilies;
}
