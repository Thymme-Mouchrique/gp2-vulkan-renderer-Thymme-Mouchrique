#include <vulkan/vulkan.h>
#include <vector>

extern const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

extern const std::vector<const char*> deviceExtensions
= {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME

};