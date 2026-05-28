#pragma once

#include <vulkan/vulkan.h>

#include "glm/glm.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "Camera.h"
#include "CommandSystem.h"
#include "CubeMapDescriptorManager.h"
#include "CubeMapPipeline.h"
#include "DepthPrepassPipeline.h"
#include "DescriptorManager.h"
#include "Image.h"
#include "Instance.h"
#include "LightingDescriptorManager.h"
#include "LightingPipeline.h"
#include "LightingSystem.h"
#include "LogicalDevice.h"
#include "Model.h"
#include "PhysicalDevice.h"
#include "Pipeline.h"
#include "SwapChain.h"
#include "SyncObjects.h"
#include "Texture.h"
#include "ToneMappingDescriptorManager.h"
#include "ToneMappingPipeline.h"
#include "VulkanAllocator.h"
#include "Window.h"
#include "ShadowSystem.h"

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

    void createIBLResources();
    void createIBLPipelines();
    void createIBLDescriptors();
    void bakeIBL();

    void createDescriptors();
    void recreateDescriptors();

    void createSyncObjects();

private:
    void recordCommandBuffer(
        VkCommandBuffer commandBuffer,
        uint32_t imageIndex);

    void recordDepthPrepass(VkCommandBuffer commandBuffer);
    void recordGeometryPass(VkCommandBuffer commandBuffer);
    void recordLightingPass(VkCommandBuffer commandBuffer);
    void recordToneMappingPass(VkCommandBuffer commandBuffer,uint32_t imageIndex);

    void renderEquirectangularToCubeMap();
    void renderIrradianceMap();

    void renderToCubeMap(Image& targetCubeMap, CubeMapPipeline& pipeline, CubeMapDescriptorManager& descriptorManager, uint32_t resolution);

private:
    void createDepthResources();
    void createGBufferResources();

    void transitionImage(VkCommandBuffer commandBuffer,VkImage image, VkImageAspectFlags aspectMask,VkImageLayout oldLayout, VkImageLayout newLayout);

    void transitionSwapChainImage(VkCommandBuffer commandBuffer, uint32_t imageIndex, VkImageLayout oldLayout,VkImageLayout newLayout);

    void transitionGBuffer(VkCommandBuffer commandBuffer, VkImageLayout oldLayout, VkImageLayout newLayout);

private:
    void updateProjection();
    void updateUniformBuffer(uint32_t currentFrame);

    float calculateExposure(float aperture, float shutterSpeed, float iso) const;

    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;

    VkFormat findDepthFormat() const;

    void handleControls(float deltaTime);
    bool isKeyPressedOnce(int key);
    void updateFpsCounter(float deltaTime);

    void printControls() const;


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

    CubeMapPipeline m_EnvironmentCubeMapPipeline;
    CubeMapPipeline m_IrradiancePipeline;

private:
    DescriptorManager m_GeometryDescriptorManager;
    LightingDescriptorManager m_LightingDescriptorManager;
    ToneMappingDescriptorManager m_ToneMappingDescriptorManager;

    CubeMapDescriptorManager m_EnvironmentCubeMapDescriptorManager;
    CubeMapDescriptorManager m_IrradianceDescriptorManager;

private:
    std::unique_ptr<Image> m_DepthImage;
    
    std::unique_ptr<Image> m_GBufferAlbedo;
    std::unique_ptr<Image> m_GBufferNormal;
    std::unique_ptr<Image> m_GBufferMaterial;
    std::unique_ptr<Image> m_GBufferPosition;

    std::unique_ptr<Image> m_HDRColor;

private:
    std::unique_ptr<Texture> m_EnvironmentHDR;
    std::unique_ptr<Image> m_EnvironmentCubeMap;
    std::unique_ptr<Image> m_IrradianceMap;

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
    float m_IBLFactor = 0.15f;

private:
//debug values
    int m_DebugMode = 0;

    bool m_AnimateSun = false;
    float m_SunAnimationTime = 0.0f;

    std::array<bool, 512> m_PreviousKeyStates{};

    bool m_PrintFps = false;
    int m_FpsFrameCounter = 0;
    float m_FpsTimer = 0.0f;
};