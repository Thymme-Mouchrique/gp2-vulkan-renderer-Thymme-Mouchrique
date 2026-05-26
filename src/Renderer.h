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

#include "DepthPrepassPipeline.h"
#include "LightingSystem.h"

#include "CubeMapPipeline.h"
#include "CubeMapDescriptorManager.h"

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

    float CalculateExposure(float aperture, float shutterSpeed, float iso);
private:
    void createDepthResources();
    void createGBufferResources();

    void createUniformBuffers();

    void createIBLResources();

    void renderEquirectangularToCubeMap();
    void renderIrradianceMap();
    void renderToCubeMap(Image& targetCubeMap, CubeMapPipeline& pipeline, CubeMapDescriptorManager& descriptorManager, uint32_t resolution);


    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features);

    VkFormat findDepthFormat();

    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void updateUniformBuffer(uint32_t currentImage);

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
    DepthPrepassPipeline m_DepthPrepassPipeline;
    Pipeline m_Pipeline;

    // Command system
    CommandSystem m_CommandSystem;

    std::unique_ptr<Texture> m_EnvironmentHDR;
    std::unique_ptr<Image> m_EnvironmentCubeMap;

    CubeMapPipeline m_CubeMapPipeline;
    CubeMapDescriptorManager m_CubeMapDescriptorManager;

    // irradiance
    std::unique_ptr<Image> m_IrradianceMap;
    CubeMapPipeline m_IrradiancePipeline;
    CubeMapDescriptorManager m_IrradianceDescriptorManager;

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

    LightingSystem m_LightingSystem;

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
   
    void updateProjection();
    float m_LastFrameTime = 0.0f;
};
