#pragma once

#include <vulkan/vulkan.h>

#include "glm/glm.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdint>
#include <memory>
#include <vector>
#include <algorithm>

#include "Instance.h"
#include "SwapChain.h"
#include "CommandSystem.h"
#include "VulkanAllocator.h"

#include "Pipeline.h"
#include "DepthPrepassPipeline.h"
#include "LightingPipeline.h"
#include "ToneMappingPipeline.h"

#include "DescriptorManager.h"
#include "LightingDescriptorManager.h"
#include "ToneMappingDescriptorManager.h"

#include "GBuffer.h"
#include "IBLSystem.h"
#include "LightingSystem.h"
#include "ShadowSystem.h"

#include "Camera.h"
#include "CameraController.h"

#include "SyncObjects.h"
#include "RenderPassRecorder.h"

#include "Model.h"
#include "Buffer.h"

class Renderer final
{
public:
    Renderer(
        Window& window,
        Instance& instance,
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkSurfaceKHR surface);

    void drawFrame();
    void recreateSwapChain();
    void cleanup();

private:
    static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;
    static constexpr uint32_t ENVIRONMENT_CUBEMAP_SIZE = 2048;
    static constexpr uint32_t IRRADIANCE_CUBEMAP_SIZE = 64;
private:
    void initializeRenderer();
    void createSwapChainResources();
    void recreateSwapChainResources();
    void cleanupSwapChainResources();

    void createPipelines();
    void recreatePipelines();

    void loadScene();
    void collectTextureReferences();

    void createUniformBuffers();
    void createLightingResources();

    void createDescriptors();
    void recreateDescriptors();

    void createSyncObjects();

private:
    void transitionImage(VkCommandBuffer commandBuffer,VkImage image, VkImageAspectFlags aspectMask,VkImageLayout oldLayout, VkImageLayout newLayout);
private:
    void updateProjection();
    void updateUniformBuffer(uint32_t currentFrame);

    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;

    VkFormat findDepthFormat() const;
    static float smoothStep(float edge0, float edge1, float x);
private:
    Window& m_Window;
    Instance& m_Instance;
    PhysicalDevice& m_PhysicalDevice;
    LogicalDevice& m_LogicalDevice;
    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;

private:
    SwapChain m_SwapChain;
    CommandSystem m_CommandSystem;
    VulkanAllocator m_Allocator;

private:
    Pipeline m_GeometryPipeline;
    DepthPrepassPipeline m_DepthPrepassPipeline;
    DepthPrepassPipeline m_ShadowPipeline;
    LightingPipeline m_LightingPipeline;
    ToneMappingPipeline m_ToneMappingPipeline;

private:
    DescriptorManager m_GeometryDescriptorManager;
    LightingDescriptorManager m_LightingDescriptorManager;
    ToneMappingDescriptorManager m_ToneMappingDescriptorManager;

private:
	GBuffer m_GBuffer;

private:
    IBLSystem m_IBLSystem;
private:
    std::vector<Model> m_Models;
    std::vector<Texture*> m_TextureRefs;

    std::vector<Buffer> m_UniformBuffers;

    LightingSystem m_LightingSystem;
    SyncObjects m_SyncObjects;

private:
        ShadowSystem m_ShadowSystem;
private:
    Camera m_Camera;
    uint32_t m_CurrentFrame = 0;
    float m_LastFrameTime = 0.0f;

    float m_ExposureMultiplier = 0.85f;
    float m_IBLFactor = 0.10f;

private:
//debug values
    int m_DebugMode = 0;

    bool m_AnimateSun = false;
    float m_SunAnimationTime = 0.0f;

    CameraController m_CameraController;
};