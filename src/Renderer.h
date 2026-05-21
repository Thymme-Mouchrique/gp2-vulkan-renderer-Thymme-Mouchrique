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
#include "CommandSystem.h"
#include "Mesh.h"
#include "Camera.h"
#include "Model.h"
#include "VulkanAllocator.h"
#include "LightingPipeline.h"
#include "LightingDescriptorManager.h"

#include "ToneMappingPipeline.h"
#include "ToneMappingDescriptorManager.h"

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

    void updateCamera(float deltaTime);
    float CalculateExposure(float aperture, float shutterSpeed, float iso);
    
    void updateMouseLook();
private:
    void createDepthResources();
    void createGBufferResources();

    void createUniformBuffers();
    void createLightBuffers();
    void createLightingCameraBuffers();

    void updateLightBuffer(uint32_t currentImage);
    void updateLightingCameraBuffer(uint32_t currentImage);

    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features);

    VkFormat findDepthFormat();

    // --- Command recording ---
    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void updateUniformBuffer(uint32_t currentImage);

    // --- Swapchain cleanup ---
    void cleanupSwapChain();

    void transitionSwapChainImage(VkCommandBuffer commandBuffer, uint32_t imageIndex, VkImageLayout oldLayout, VkImageLayout newLayout);
    void transitionImage(VkCommandBuffer commandBuffer,VkImage image,VkImageAspectFlags aspectMask,VkImageLayout oldLayout,VkImageLayout newLayout);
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

    //lighting pipeline
    //Pipeline m_LightingPipeline;

    // Command system
    CommandSystem m_CommandSystem;

    // Sync
    SyncObjects m_SyncObjects;

    // idk what to call this
    size_t m_CurrentFrame = 0;
    const int MAX_FRAMES_IN_FLIGHT = 2;

    // Allocators
	VulkanAllocator m_Allocator;

    // models
    std::vector<Model> m_Models;
    
    // buffers
    std::vector<Buffer> m_UniformBuffers;
    std::vector<Buffer> m_LightBuffers;
    std::vector<Buffer> m_LightingCameraBuffers;

    // Descriptors
    DescriptorManager m_DescriptorManager;

    // Texture
	std::vector<Texture*> m_TextureRefs;
    std::unique_ptr<Texture> m_Texture;

    // lighting 
    LightingPipeline m_LightingPipeline;
    LightingDescriptorManager m_LightingDescriptorManager;

    // tone mapping 
    ToneMappingPipeline m_ToneMappingPipeline;
    ToneMappingDescriptorManager m_ToneMappingDescriptorManager;

    // Depth
    std::unique_ptr<Image> m_DepthImage;

    // materials
    std::unique_ptr<Image> m_GBufferAlbedo;
    std::unique_ptr<Image> m_GBufferNormal;
    std::unique_ptr<Image> m_GBufferMaterial;
    std::unique_ptr<Image> m_GBufferPosition;
    std::unique_ptr<Image> m_HDRColor;

    // cam
    //TODO: move camera values into camera class
    Camera m_Camera;
    float m_Fov = 60.0f;

    float m_Aperture = 2.8f;
    float m_ShutterSpeed = 1.0f / 30.0f;
    float m_ISO = 1600.0f;

    void updateProjection();

    float m_LastFrameTime = 0.0f;

    bool m_FirstMouse = true;
    double m_LastMouseX = 0.0;
    double m_LastMouseY = 0.0;
};
