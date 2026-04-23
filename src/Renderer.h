#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <memory>

#include "Window.h"
#include "Instance.h"
#include "PhysicalDevice.h"
#include "LogicalDevice.h"
#include "SwapChain.h"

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
    void createRenderPass();
    void createDescriptorSetLayout();
    void createGraphicsPipeline();
    void createFramebuffers();
    void createDepthResources();
    void createCommandPool();
    void createCommandBuffers();
    void createSyncObjects();
    void createDescriptorPool();
    void createDescriptorSets();
    void createVertexBuffer();
    void createUniformBuffers();
    void createTextureImage();
    void createTextureImageView();
    void createTextureSampler();

    // --- Helpers moved from main ---
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
    void createBuffer(VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkBuffer& buffer,
        VkDeviceMemory& bufferMemory);

    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

    void createImage(uint32_t width,
        uint32_t height,
        VkFormat format,
        VkImageTiling tiling,
        VkImageUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkImage& image,
        VkDeviceMemory& imageMemory,
        uint32_t mipLevels);

    VkImageView createImageView(VkImage image,
        VkFormat format,
        VkImageAspectFlags aspectFlags,
        uint32_t mipLevels);

    void transitionImageLayout(VkImage image,
        VkFormat format,
        VkImageLayout oldLayout,
        VkImageLayout newLayout,
        uint32_t mipLevels);

    void generateMipmaps(VkImage image,
        VkFormat imageFormat,
        int32_t texWidth,
        int32_t texHeight,
        uint32_t mipLevels);

    void copyBufferToImage(VkBuffer buffer,
        VkImage image,
        uint32_t width,
        uint32_t height);

    std::vector<char> readFile(const std::string& filename);

    VkShaderModule createShaderModule(const std::vector<char>& code);

    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features);

    bool hasStencilComponent(VkFormat format);
    VkFormat findDepthFormat();

    // --- Swapchain helpers ---
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
    VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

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
    VkRenderPass m_RenderPass{};
    VkPipelineLayout m_PipelineLayout{};
    VkPipeline m_GraphicsPipeline{};

    // Framebuffers
    std::vector<VkFramebuffer> m_SwapChainFramebuffers;

    // Command system
    VkCommandPool m_CommandPool{};
    std::vector<VkCommandBuffer> m_CommandBuffers;

    // Sync
    std::vector<VkSemaphore> m_ImageAvailableSemaphores;
    std::vector<VkSemaphore> m_RenderFinishedSemaphores;
    std::vector<VkFence> m_InFlightFences;
    size_t m_CurrentFrame = 0;
    const int MAX_FRAMES_IN_FLIGHT = 2;

    // Buffers
    VkBuffer m_VertexBuffer{};
    VkDeviceMemory m_VertexBufferMemory{};

    std::vector<VkBuffer> m_UniformBuffers;
    std::vector<VkDeviceMemory> m_UniformBuffersMemory;
    std::vector<void*> m_UniformBuffersMapped;

    // Descriptors
    VkDescriptorSetLayout m_DescriptorSetLayout{};
    VkDescriptorPool m_DescriptorPool{};
    std::vector<VkDescriptorSet> m_DescriptorSets;

    // Texture
    VkImage m_TextureImage{};
    VkDeviceMemory m_TextureImageMemory{};
    VkImageView m_TextureImageView{};
    VkSampler m_TextureSampler{};
    uint32_t m_TextureWidth = 0;
    uint32_t m_TextureHeight = 0;
    uint32_t m_MipLevels = 1;

    // Depth
    VkImage m_DepthImage{};
    VkDeviceMemory m_DepthImageMemory{};
    VkImageView m_DepthImageView{};
};
