#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <memory>

#include "Window.h"
#include "Instance.h"
#include "PhysicalDevice.h"
#include "LogicalDevice.h"
#include "SwapChain.h"
#include "Texture.h"
#include "Buffer.h"
#include "Pipeline.h"
#include "DescriptorManager.h"
#include "SyncObjects.h"

class Renderer
{
public:
    Renderer(Window& window,
        Instance& instance,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkSurfaceKHR surface);

    void drawFrame();
    void cleanup();
    void recreateSwapChain();

private:
    // --- Core creation ---
    void createFramebuffers();
    void createDepthResources();
    void createCommandPool();
    void createCommandBuffers();
    void createVertexBuffer();
    void createUniformBuffers();

    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features);

    VkFormat findDepthFormat();

    // --- Command recording ---
    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void updateUniformBuffer(uint32_t currentImage);

    // --- Swapchain cleanup ---
    void cleanupSwapChain();

private:
    // References to external objects
    Window& m_Window;
    Instance& m_Instance;
    PhysicalDevice& m_PhysicalDevice;
    LogicalDevice& m_LogicalDevice;
    VkSurfaceKHR m_Surface;

    // Swapchain
    SwapChain m_SwapChain;

    // Render pipeline
    Pipeline m_Pipeline;

    // Framebuffers
    std::vector<VkFramebuffer> m_SwapChainFramebuffers;

    // Command system
    VkCommandPool m_CommandPool{};
    std::vector<VkCommandBuffer> m_CommandBuffers;

    // Sync
    SyncObjects m_SyncObjects;

    // idk what to call this
    size_t m_CurrentFrame = 0;
    const int MAX_FRAMES_IN_FLIGHT = 2;

    // Buffers
    Buffer m_VertexBuffer;
    std::vector<Buffer> m_UniformBuffers;

    // Descriptors
    DescriptorManager m_DescriptorManager;

    // Texture
    std::unique_ptr<Texture> m_Texture;

    // Depth
    std::unique_ptr<Image> m_DepthImage;
};
