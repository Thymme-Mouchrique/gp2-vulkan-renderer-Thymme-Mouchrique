#pragma once

#include <vulkan/vulkan.h>

#include <memory>
#include <vector>

#include "CommandSystem.h"
#include "Image.h"
#include "LogicalDevice.h"
#include "PhysicalDevice.h"
#include "SwapChain.h"
#include "VulkanAllocator.h"

class GBuffer final
{
public:
    GBuffer() = default;

    GBuffer(
        VulkanAllocator& allocator,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        const SwapChain& swapChain);

    GBuffer(const GBuffer&) = delete;
    GBuffer& operator=(const GBuffer&) = delete;

    GBuffer(GBuffer&&) noexcept = default;
    GBuffer& operator=(GBuffer&&) noexcept = default;

    void create(
        VulkanAllocator& allocator,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        const SwapChain& swapChain);

    void cleanup();

    VkExtent2D extent() const { return m_Extent; }

    Image& depth() { return *m_Depth; }
    Image& albedo() { return *m_Albedo; }
    Image& normal() { return *m_Normal; }
    Image& material() { return *m_Material; }
    Image& position() { return *m_Position; }
    Image& hdrColor() { return *m_HDRColor; }

    const Image& depth() const { return *m_Depth; }
    const Image& albedo() const { return *m_Albedo; }
    const Image& normal() const { return *m_Normal; }
    const Image& material() const { return *m_Material; }
    const Image& position() const { return *m_Position; }
    const Image& hdrColor() const { return *m_HDRColor; }

    VkFormat depthFormat() const { return m_DepthFormat; }

    void transitionColorAttachments(
        VkCommandBuffer commandBuffer,
        VkImageLayout oldLayout,
        VkImageLayout newLayout);

    void transitionGBufferAttachments(
        VkCommandBuffer commandBuffer,
        VkImageLayout oldLayout,
        VkImageLayout newLayout);

private:
    VkFormat findDepthFormat() const;

    VkFormat findSupportedFormat(
        const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features) const;

    void createDepthImage();
    void createColorImages();

    void transitionImage(
        VkCommandBuffer commandBuffer,
        VkImage image,
        VkImageAspectFlags aspectMask,
        VkImageLayout oldLayout,
        VkImageLayout newLayout) const;

private:
    VulkanAllocator* m_Allocator = nullptr;
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;
    CommandSystem* m_CommandSystem = nullptr;

    VkExtent2D m_Extent{};

    VkFormat m_DepthFormat = VK_FORMAT_UNDEFINED;

    std::unique_ptr<Image> m_Depth;
    std::unique_ptr<Image> m_Albedo;
    std::unique_ptr<Image> m_Normal;
    std::unique_ptr<Image> m_Material;
    std::unique_ptr<Image> m_Position;
    std::unique_ptr<Image> m_HDRColor;
};