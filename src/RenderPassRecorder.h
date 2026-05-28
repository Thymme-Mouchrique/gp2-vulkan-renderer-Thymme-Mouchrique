#pragma once

#include <vulkan/vulkan.h>

#include <vector>

#include "DepthPrepassPipeline.h"
#include "DescriptorManager.h"
#include "GBuffer.h"
#include "LightingDescriptorManager.h"
#include "LightingPipeline.h"
#include "Model.h"
#include "Pipeline.h"
#include "ShadowSystem.h"
#include "SwapChain.h"
#include "ToneMappingDescriptorManager.h"
#include "ToneMappingPipeline.h"

class RenderPassRecorder final
{
public:
    static void recordFrame(
        VkCommandBuffer commandBuffer,
        uint32_t imageIndex,
        uint32_t currentFrame,
        const SwapChain& swapChain,
        GBuffer& gBuffer,
        ShadowSystem& shadowSystem,
        DepthPrepassPipeline& depthPrepassPipeline,
        DepthPrepassPipeline& shadowPipeline,
        Pipeline& geometryPipeline,
        LightingPipeline& lightingPipeline,
        ToneMappingPipeline& toneMappingPipeline,
        DescriptorManager& geometryDescriptorManager,
        LightingDescriptorManager& lightingDescriptorManager,
        ToneMappingDescriptorManager& toneMappingDescriptorManager,
        const std::vector<Model>& models,
        float iblFactor,
        float exposure,
        int debugMode);

private:
    static void recordDepthPrepass(
        VkCommandBuffer commandBuffer,
        uint32_t currentFrame,
        const SwapChain& swapChain,
        GBuffer& gBuffer,
        DepthPrepassPipeline& depthPrepassPipeline,
        DescriptorManager& geometryDescriptorManager,
        const std::vector<Model>& models);

    static void recordGeometryPass(
        VkCommandBuffer commandBuffer,
        uint32_t currentFrame,
        const SwapChain& swapChain,
        GBuffer& gBuffer,
        Pipeline& geometryPipeline,
        DescriptorManager& geometryDescriptorManager,
        const std::vector<Model>& models);

    static void recordLightingPass(
        VkCommandBuffer commandBuffer,
        uint32_t currentFrame,
        const SwapChain& swapChain,
        GBuffer& gBuffer,
        LightingPipeline& lightingPipeline,
        LightingDescriptorManager& lightingDescriptorManager,
        float iblFactor,
        int debugMode);

    static void recordToneMappingPass(
        VkCommandBuffer commandBuffer,
        uint32_t imageIndex,
        uint32_t currentFrame,
        const SwapChain& swapChain,
        GBuffer& gBuffer,
        ToneMappingPipeline& toneMappingPipeline,
        ToneMappingDescriptorManager& toneMappingDescriptorManager,
        float exposure,
        int debugMode);

    static void transitionSwapChainImage(
        VkCommandBuffer commandBuffer,
        const SwapChain& swapChain,
        uint32_t imageIndex,
        VkImageLayout oldLayout,
        VkImageLayout newLayout);

    static void transitionImage(
        VkCommandBuffer commandBuffer,
        VkImage image,
        VkImageAspectFlags aspectMask,
        VkImageLayout oldLayout,
        VkImageLayout newLayout);
};