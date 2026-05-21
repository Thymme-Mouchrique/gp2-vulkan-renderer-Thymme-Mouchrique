#include <stdexcept>
#include "SwapChain.h"

#include <vulkan/vulkan.h>
#include <vector>
#include <algorithm>

SwapChain::SwapChain(SwapChain&& other) noexcept
{
    m_PhysicalDevice = other.m_PhysicalDevice;
    m_LogicalDevice = other.m_LogicalDevice;
    m_Surface = other.m_Surface;
    m_SwapChain = other.m_SwapChain;
    m_Images = std::move(other.m_Images);
    m_ImageViews = std::move(other.m_ImageViews);
    m_ImageFormat = other.m_ImageFormat;
    m_Extent = other.m_Extent;

    other.m_SwapChain = VK_NULL_HANDLE;
}

SwapChain& SwapChain::operator=(SwapChain&& other) noexcept
{
    if (this != &other)
    {
        destroy();

        m_PhysicalDevice = other.m_PhysicalDevice;
        m_LogicalDevice = other.m_LogicalDevice;
        m_Surface = other.m_Surface;
        m_SwapChain = other.m_SwapChain;
        m_Images = std::move(other.m_Images);
        m_ImageViews = std::move(other.m_ImageViews);
        m_ImageFormat = other.m_ImageFormat;
        m_Extent = other.m_Extent;

        other.m_SwapChain = VK_NULL_HANDLE;
    }
    return *this;
}


SwapChain::SwapChain(
    const PhysicalDevice& physicalDevice,
    const LogicalDevice& logicalDevice,
    VkSurfaceKHR surface,
    uint32_t width,
    uint32_t height
)
    : m_PhysicalDevice(&physicalDevice),
    m_LogicalDevice(&logicalDevice),
    m_Surface(surface)
{
    create(width, height);
}

SwapChain::~SwapChain()
{
    destroy();
}

const std::vector<VkImage>& SwapChain::images() const
{
    return m_Images;
}

void SwapChain::recreate(uint32_t width, uint32_t height)
{
    destroy();
    create(width, height);
}

void SwapChain::destroy()
{
    if (m_LogicalDevice && m_LogicalDevice->handle() != VK_NULL_HANDLE)
    {
        for (auto view : m_ImageViews)
            vkDestroyImageView(m_LogicalDevice->handle(), view, nullptr);

        m_ImageViews.clear();

        if (m_SwapChain != VK_NULL_HANDLE)
        {
            vkDestroySwapchainKHR(m_LogicalDevice->handle(), m_SwapChain, nullptr);
            m_SwapChain = VK_NULL_HANDLE;
        }
    }
}

void SwapChain::create(uint32_t width, uint32_t height)
{
    auto support = m_PhysicalDevice->querySwapChainSupport();

    VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(support.formats);
    VkPresentModeKHR presentMode = choosePresentMode(support.presentModes);
    VkExtent2D extent = chooseExtent(support.capabilities, width, height);

    uint32_t imageCount = support.capabilities.minImageCount + 1;
    if (support.capabilities.maxImageCount > 0 &&
        imageCount > support.capabilities.maxImageCount)
    {
        imageCount = support.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = m_Surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;;

    QueueFamilyIndices indices = m_PhysicalDevice->queueFamilies();
    uint32_t queueIndices[] = {
        indices.graphicsFamily.value(),
        indices.presentFamily.value()
    };

    if (indices.graphicsFamily != indices.presentFamily)
    {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = queueIndices;
    }
    else
    {
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    info.preTransform = support.capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = presentMode;
    info.clipped = VK_TRUE;
    info.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(m_LogicalDevice->handle(), &info, nullptr, &m_SwapChain) != VK_SUCCESS)
        throw std::runtime_error("failed to create swap chain");

    vkGetSwapchainImagesKHR(m_LogicalDevice->handle(), m_SwapChain, &imageCount, nullptr);
    m_Images.resize(imageCount);
    vkGetSwapchainImagesKHR(m_LogicalDevice->handle(), m_SwapChain, &imageCount, m_Images.data());

    m_ImageFormat = surfaceFormat.format;
    m_Extent = extent;

    m_ImageViews.resize(m_Images.size());
    for (size_t i = 0; i < m_Images.size(); i++)
        m_ImageViews[i] = createImageView(m_Images[i], m_ImageFormat);
}

VkSurfaceFormatKHR SwapChain::chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats)
{
    for (const auto& f : formats)
    {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            return f;
    }
    return formats[0];
}

VkPresentModeKHR SwapChain::choosePresentMode(const std::vector<VkPresentModeKHR>& modes)
{
    for (auto m : modes)
        if (m == VK_PRESENT_MODE_MAILBOX_KHR)
            return m;

    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D SwapChain::chooseExtent(const VkSurfaceCapabilitiesKHR& caps, uint32_t width, uint32_t height)
{
    if (caps.currentExtent.width != UINT32_MAX)
        return caps.currentExtent;

    VkExtent2D actual = { width, height };

    actual.width = std::max(caps.minImageExtent.width,
        std::min(caps.maxImageExtent.width, actual.width));

    actual.height = std::max(caps.minImageExtent.height,
        std::min(caps.maxImageExtent.height, actual.height));

    return actual;
}

VkImageView SwapChain::createImageView(VkImage image, VkFormat format)
{
    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = image;
    info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    info.format = format;
    info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    info.subresourceRange.baseMipLevel = 0;
    info.subresourceRange.levelCount = 1;
    info.subresourceRange.baseArrayLayer = 0;
    info.subresourceRange.layerCount = 1;

    VkImageView view;
    if (vkCreateImageView(m_LogicalDevice->handle(), &info, nullptr, &view) != VK_SUCCESS)
        throw std::runtime_error("failed to create swapchain image view");

    return view;
}