#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include "PhysicalDevice.h"
#include "LogicalDevice.h"

class SwapChain {
public:
    SwapChain() = default;
    SwapChain(
        const PhysicalDevice& physicalDevice,
        const LogicalDevice& logicalDevice,
        VkSurfaceKHR surface,
        uint32_t width,
        uint32_t height
    );

    ~SwapChain();

    SwapChain(const SwapChain&) = delete;
    SwapChain& operator=(const SwapChain&) = delete;

    SwapChain(SwapChain&& other) noexcept;
    SwapChain& operator=(SwapChain&& other) noexcept;


    VkSwapchainKHR handle() const { return m_SwapChain; }
    VkFormat imageFormat() const { return m_ImageFormat; }
	uint32_t imageCount() const { return static_cast<uint32_t>(m_Images.size()); }
    VkExtent2D extent() const { return m_Extent; }

    const std::vector<VkImageView>& imageViews() const { return m_ImageViews; }

    const std::vector<VkImage>& images() const;

    void recreate(uint32_t width, uint32_t height);
private:
    const PhysicalDevice* m_PhysicalDevice = nullptr;
    const LogicalDevice* m_LogicalDevice = nullptr;
    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;

    VkSwapchainKHR m_SwapChain = VK_NULL_HANDLE;
    std::vector<VkImage> m_Images;
    std::vector<VkImageView> m_ImageViews;

    VkFormat m_ImageFormat{};
    VkExtent2D m_Extent{};

    void create(uint32_t width, uint32_t height);
    void destroy();

    VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);
    VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes);
    VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t width, uint32_t height);

    VkImageView createImageView(VkImage image, VkFormat format);
};
