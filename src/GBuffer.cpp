#include "GBuffer.h"

#include <stdexcept>

GBuffer::GBuffer(
    VulkanAllocator& allocator,
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    const SwapChain& swapChain)
{
    create(
        allocator,
        physicalDevice,
        logicalDevice,
        commandSystem,
        swapChain);
}

void GBuffer::create(
    VulkanAllocator& allocator,
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    const SwapChain& swapChain)
{
    cleanup();

    m_Allocator = &allocator;
    m_PhysicalDevice = &physicalDevice;
    m_LogicalDevice = &logicalDevice;
    m_CommandSystem = &commandSystem;

    m_Extent = swapChain.extent();

    createDepthImage();
    createColorImages();
}

void GBuffer::cleanup()
{
    m_HDRColor.reset();
    m_Position.reset();
    m_Material.reset();
    m_Normal.reset();
    m_Albedo.reset();
    m_Depth.reset();

    m_DepthFormat = VK_FORMAT_UNDEFINED;
    m_Extent = {};

    m_CommandSystem = nullptr;
    m_LogicalDevice = nullptr;
    m_PhysicalDevice = nullptr;
    m_Allocator = nullptr;
}

void GBuffer::createDepthImage()
{
    m_DepthFormat = findDepthFormat();

    m_Depth = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        m_Extent.width,
        m_Extent.height,
        m_DepthFormat,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_DEPTH_BIT,
        1);

    VkCommandBuffer commandBuffer = m_CommandSystem->beginSingleTime();

    m_Depth->transitionLayout(
        commandBuffer,
        m_DepthFormat,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        1);

    m_CommandSystem->endSingleTime(commandBuffer);
}

void GBuffer::createColorImages()
{
    const uint32_t width = m_Extent.width;
    const uint32_t height = m_Extent.height;

    m_Albedo = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_Normal = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R16G16B16A16_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_Material = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_Position = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R16G16B16A16_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    m_HDRColor = std::make_unique<Image>(
        *m_Allocator,
        *m_PhysicalDevice,
        *m_LogicalDevice,
        width,
        height,
        VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        VK_IMAGE_ASPECT_COLOR_BIT,
        1);

    VkCommandBuffer commandBuffer = m_CommandSystem->beginSingleTime();

    transitionColorAttachments(
        commandBuffer,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    m_CommandSystem->endSingleTime(commandBuffer);
}

void GBuffer::transitionColorAttachments(
    VkCommandBuffer commandBuffer,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    Image* images[] =
    {
        m_Albedo.get(),
        m_Normal.get(),
        m_Material.get(),
        m_Position.get(),
        m_HDRColor.get()
    };

    for (Image* image : images)
    {
        transitionImage(
            commandBuffer,
            image->handle(),
            VK_IMAGE_ASPECT_COLOR_BIT,
            oldLayout,
            newLayout);
    }
}

void GBuffer::transitionGBufferAttachments(
    VkCommandBuffer commandBuffer,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    Image* images[] =
    {
        m_Albedo.get(),
        m_Normal.get(),
        m_Material.get(),
        m_Position.get()
    };

    for (Image* image : images)
    {
        transitionImage(
            commandBuffer,
            image->handle(),
            VK_IMAGE_ASPECT_COLOR_BIT,
            oldLayout,
            newLayout);
    }
}

VkFormat GBuffer::findDepthFormat() const
{
    return findSupportedFormat(
        {
            VK_FORMAT_D32_SFLOAT,
            VK_FORMAT_D32_SFLOAT_S8_UINT,
            VK_FORMAT_D24_UNORM_S8_UINT
        },
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

VkFormat GBuffer::findSupportedFormat(
    const std::vector<VkFormat>& candidates,
    VkImageTiling tiling,
    VkFormatFeatureFlags features) const
{
    for (VkFormat format : candidates)
    {
        VkFormatProperties properties{};

        vkGetPhysicalDeviceFormatProperties(
            m_PhysicalDevice->handle(),
            format,
            &properties);

        if (tiling == VK_IMAGE_TILING_LINEAR &&
            (properties.linearTilingFeatures & features) == features)
        {
            return format;
        }

        if (tiling == VK_IMAGE_TILING_OPTIMAL &&
            (properties.optimalTilingFeatures & features) == features)
        {
            return format;
        }
    }

    throw std::runtime_error("failed to find supported format");
}

void GBuffer::transitionImage(
    VkCommandBuffer commandBuffer,
    VkImage image,
    VkImageAspectFlags aspectMask,
    VkImageLayout oldLayout,
    VkImageLayout newLayout) const
{
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;

    barrier.subresourceRange.aspectMask = aspectMask;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.srcAccessMask = VK_ACCESS_2_NONE;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    else
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_MEMORY_READ_BIT |
            VK_ACCESS_2_MEMORY_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT |
            VK_ACCESS_2_MEMORY_WRITE_BIT;
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}