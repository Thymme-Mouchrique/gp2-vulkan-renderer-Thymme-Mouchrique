#include "LogicalDevice.h"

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
    std::set<uint32_t> uniqueFamilies = {
        m_QueueFamilies.graphicsFamily.value(),
        m_QueueFamilies.presentFamily.value()
    };

    float priority = 1.0f;
    for (uint32_t family : uniqueFamilies) {
        VkDeviceQueueCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        info.queueFamilyIndex = family;
        info.queueCount = 1;
        info.pQueuePriorities = &priority;
        queueCreateInfos.push_back(info);
    }

    VkPhysicalDeviceFeatures features{};

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &features;

    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();

    if (enableValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }

    if (vkCreateDevice(physicalDevice.handle(), &createInfo, nullptr, &m_Device) != VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create logical device");
    }

    vkGetDeviceQueue(m_Device, m_QueueFamilies.graphicsFamily.value(), 0, &m_GraphicsQueue);
    vkGetDeviceQueue(m_Device, m_QueueFamilies.presentFamily.value(), 0, &m_PresentQueue);
}

LogicalDevice::~LogicalDevice()
{
    if (m_Device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_Device, nullptr);
    }
}
