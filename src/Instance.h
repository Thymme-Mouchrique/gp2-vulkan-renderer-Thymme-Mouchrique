#pragma once

#include <vulkan/vulkan.h>
#include <vector>

class Instance {
public:
    Instance(bool enableValidationLayers);
    ~Instance();

    VkInstance handle() const { return m_Instance; }

private:
    VkInstance m_Instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
    bool m_EnableValidation = false;

    void createInstance();
    void setupDebugMessenger();

    bool checkValidationLayerSupport();
    std::vector<const char*> getRequiredExtensions();
    void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
};
