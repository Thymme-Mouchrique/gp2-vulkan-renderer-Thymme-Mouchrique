#include "LogicalDevice.h"

#include <stdexcept>
#include <set>
#include <vector>

LogicalDevice::LogicalDevice(LogicalDevice&& other) noexcept
    : m_Device(other.m_Device),
    m_GraphicsQueue(other.m_GraphicsQueue),
    m_PresentQueue(other.m_PresentQueue),
    m_QueueFamilies(other.m_QueueFamilies)
{
    other.m_Device = VK_NULL_HANDLE;
    other.m_GraphicsQueue = VK_NULL_HANDLE;
    other.m_PresentQueue = VK_NULL_HANDLE;
}

LogicalDevice& LogicalDevice::operator=(LogicalDevice&& other) noexcept
{
    if (this != &other)
    {
        if (m_Device != VK_NULL_HANDLE)
        {
            vkDestroyDevice(m_Device, nullptr);
        }

        m_Device = other.m_Device;
        m_GraphicsQueue = other.m_GraphicsQueue;
        m_PresentQueue = other.m_PresentQueue;
        m_QueueFamilies = other.m_QueueFamilies;

        other.m_Device = VK_NULL_HANDLE;
        other.m_GraphicsQueue = VK_NULL_HANDLE;
        other.m_PresentQueue = VK_NULL_HANDLE;
    }

    return *this;
}

LogicalDevice::LogicalDevice(
    const PhysicalDevice& physicalDevice,
    const std::vector<const char*>& deviceExtensions,
    bool enableValidationLayers
)
{
    m_QueueFamilies = physicalDevice.queueFamilies();

    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

    std::set<uint32_t> uniqueFamilies =
    {
        m_QueueFamilies.graphicsFamily.value(),
        m_QueueFamilies.presentFamily.value()
    };

    float priority = 1.0f;

    for (uint32_t family : uniqueFamilies)
    {
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = family;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;

        queueCreateInfos.push_back(queueInfo);
    }

    VkPhysicalDeviceVulkan13Features availableVulkan13Features{};
    availableVulkan13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

    VkPhysicalDeviceFeatures2 availableFeatures{};
    availableFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    availableFeatures.pNext = &availableVulkan13Features;

    vkGetPhysicalDeviceFeatures2(
        physicalDevice.handle(),
        &availableFeatures
    );

    if (!availableVulkan13Features.synchronization2)
    {
        throw std::runtime_error("selected GPU does not support synchronization2");
    }
    if (!availableVulkan13Features.dynamicRendering)
    {
        throw std::runtime_error("selected GPU does not support dynamic rendering");
    }
    if (!availableFeatures.features.samplerAnisotropy)
    {
        throw std::runtime_error("selected GPU does not support sampler anisotropy");
    }

    VkPhysicalDeviceVulkan13Features vulkan13Features{};
    vulkan13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    vulkan13Features.synchronization2 = VK_TRUE;
    vulkan13Features.dynamicRendering = VK_TRUE;

    VkPhysicalDeviceFeatures2 enabledFeatures{};
    enabledFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    enabledFeatures.features.samplerAnisotropy = VK_TRUE;
    enabledFeatures.pNext = &vulkan13Features;

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pNext = &enabledFeatures;

    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();

    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();

    createInfo.pEnabledFeatures = nullptr;

    if (enableValidationLayers)
    {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }
    else
    {
        createInfo.enabledLayerCount = 0;
        createInfo.ppEnabledLayerNames = nullptr;
    }

    if (vkCreateDevice(
        physicalDevice.handle(),
        &createInfo,
        nullptr,
        &m_Device) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create logical device");
    }

    vkGetDeviceQueue(
        m_Device,
        m_QueueFamilies.graphicsFamily.value(),
        0,
        &m_GraphicsQueue
    );

    vkGetDeviceQueue(
        m_Device,
        m_QueueFamilies.presentFamily.value(),
        0,
        &m_PresentQueue
    );
}

LogicalDevice::~LogicalDevice()
{
    if (m_Device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(m_Device, nullptr);
    }
}