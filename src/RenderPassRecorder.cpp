#include "RenderPassRecorder.h"
#include "RendererTypes.h"

#include <stdexcept>

void RenderPassRecorder::recordFrame(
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
    int debugMode)
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to begin recording command buffer");
    }

    recordDepthPrepass(
        commandBuffer,
        currentFrame,
        swapChain,
        gBuffer,
        depthPrepassPipeline,
        geometryDescriptorManager,
        models);

    shadowSystem.recordPass(
        commandBuffer,
        shadowPipeline,
        geometryDescriptorManager.set(currentFrame),
        models);

    shadowSystem.transitionToSampled(commandBuffer);

    recordGeometryPass(
        commandBuffer,
        currentFrame,
        swapChain,
        gBuffer,
        geometryPipeline,
        geometryDescriptorManager,
        models);

    gBuffer.transitionGBufferAttachments(
        commandBuffer,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    recordLightingPass(
        commandBuffer,
        currentFrame,
        swapChain,
        gBuffer,
        lightingPipeline,
        lightingDescriptorManager,
        iblFactor,
        debugMode);

    transitionImage(
        commandBuffer,
        gBuffer.hdrColor().handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    recordToneMappingPass(
        commandBuffer,
        imageIndex,
        currentFrame,
        swapChain,
        gBuffer,
        toneMappingPipeline,
        toneMappingDescriptorManager,
        exposure,
        debugMode);

    transitionImage(
        commandBuffer,
        gBuffer.hdrColor().handle(),
        VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    gBuffer.transitionGBufferAttachments(
        commandBuffer,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    shadowSystem.transitionToAttachment(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer");
    }
}

void RenderPassRecorder::recordDepthPrepass(
    VkCommandBuffer commandBuffer,
    uint32_t currentFrame,
    const SwapChain& swapChain,
    GBuffer& gBuffer,
    DepthPrepassPipeline& depthPrepassPipeline,
    DescriptorManager& geometryDescriptorManager,
    const std::vector<Model>& models)
{
    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = gBuffer.depth().view();
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue = clearDepth;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = swapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 0;
    renderingInfo.pColorAttachments = nullptr;
    renderingInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(swapChain.extent().width);
    viewport.height = static_cast<float>(swapChain.extent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = swapChain.extent();

    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        depthPrepassPipeline.handle());

    VkDescriptorSet descriptorSet =
        geometryDescriptorManager.set(currentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        depthPrepassPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    for (const Model& model : models)
    {
        model.draw(commandBuffer, depthPrepassPipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);
}

void RenderPassRecorder::recordGeometryPass(
    VkCommandBuffer commandBuffer,
    uint32_t currentFrame,
    const SwapChain& swapChain,
    GBuffer& gBuffer,
    Pipeline& geometryPipeline,
    DescriptorManager& geometryDescriptorManager,
    const std::vector<Model>& models)
{
    VkClearValue clearColor{};
    clearColor.color = { {0.0f, 0.0f, 0.0f, 0.0f} };

    VkClearValue clearDepth{};
    clearDepth.depthStencil = { 1.0f, 0 };

    VkRenderingAttachmentInfo gbufferAttachments[4]{};

    Image* gbufferImages[4] =
    {
        &gBuffer.albedo(),
        &gBuffer.normal(),
        &gBuffer.material(),
        &gBuffer.position()
    };

    for (uint32_t i = 0; i < 4; ++i)
    {
        gbufferAttachments[i].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        gbufferAttachments[i].imageView = gbufferImages[i]->view();
        gbufferAttachments[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        gbufferAttachments[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gbufferAttachments[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gbufferAttachments[i].clearValue = clearColor;
    }

    VkRenderingAttachmentInfo depthAttachment{};
    depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthAttachment.imageView = gBuffer.depth().view();
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue = clearDepth;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = swapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 4;
    renderingInfo.pColorAttachments = gbufferAttachments;
    renderingInfo.pDepthAttachment = &depthAttachment;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        geometryPipeline.handle());

    VkDescriptorSet descriptorSet =
        geometryDescriptorManager.set(currentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        geometryPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    for (const Model& model : models)
    {
        model.draw(commandBuffer, geometryPipeline.layout());
    }

    vkCmdEndRendering(commandBuffer);
}

void RenderPassRecorder::recordLightingPass(
    VkCommandBuffer commandBuffer,
    uint32_t currentFrame,
    const SwapChain& swapChain,
    GBuffer& gBuffer,
    LightingPipeline& lightingPipeline,
    LightingDescriptorManager& lightingDescriptorManager,
    float iblFactor,
    int debugMode)
{
    VkClearValue clearColor{};
    clearColor.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

    VkRenderingAttachmentInfo hdrAttachment{};
    hdrAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    hdrAttachment.imageView = gBuffer.hdrColor().view();
    hdrAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    hdrAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    hdrAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    hdrAttachment.clearValue = clearColor;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = swapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &hdrAttachment;
    renderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        lightingPipeline.handle());

    VkDescriptorSet descriptorSet = lightingDescriptorManager.set(currentFrame);

    vkCmdBindDescriptorSets(commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,lightingPipeline.layout(),0,1,&descriptorSet,0, nullptr);

    LightingPushConstants lightingPush{};
    lightingPush.iblFactor = iblFactor;
    lightingPush.debugMode = debugMode;

    vkCmdPushConstants(
        commandBuffer,
        lightingPipeline.layout(),
        VK_SHADER_STAGE_FRAGMENT_BIT,
        0,
        sizeof(LightingPushConstants),
        &lightingPush);

    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer);
}

void RenderPassRecorder::recordToneMappingPass(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex,
    uint32_t currentFrame,
    const SwapChain& swapChain,
    GBuffer& gBuffer,
    ToneMappingPipeline& toneMappingPipeline,
    ToneMappingDescriptorManager& toneMappingDescriptorManager,
    float exposure,
    int debugMode)
{
    VkClearValue clearColor{};
    clearColor.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

    transitionSwapChainImage(
        commandBuffer,
        swapChain,
        imageIndex,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo swapchainAttachment{};
    swapchainAttachment.sType =VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    swapchainAttachment.imageView = swapChain.imageViews()[imageIndex];
    swapchainAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    swapchainAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    swapchainAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    swapchainAttachment.clearValue = clearColor;

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = { 0, 0 };
    renderingInfo.renderArea.extent = swapChain.extent();
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &swapchainAttachment;
    renderingInfo.pDepthAttachment = nullptr;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        toneMappingPipeline.handle());

    VkDescriptorSet descriptorSet =
        toneMappingDescriptorManager.set(currentFrame);

    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        toneMappingPipeline.layout(),
        0,
        1,
        &descriptorSet,
        0,
        nullptr);

    ToneMappingPushConstants pushConstants{};
    pushConstants.exposure = exposure;
    pushConstants.debugMode = debugMode;

    vkCmdPushConstants(
        commandBuffer,
        toneMappingPipeline.layout(),
        VK_SHADER_STAGE_FRAGMENT_BIT,
        0,
        sizeof(ToneMappingPushConstants),
        &pushConstants);

    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer);

    transitionSwapChainImage(
        commandBuffer,
        swapChain,
        imageIndex,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

void RenderPassRecorder::transitionSwapChainImage(
    VkCommandBuffer commandBuffer,
    const SwapChain& swapChain,
    uint32_t imageIndex,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
{
    transitionImage(
        commandBuffer,
        swapChain.images()[imageIndex],
        VK_IMAGE_ASPECT_COLOR_BIT,
        oldLayout,
        newLayout);
}

void RenderPassRecorder::transitionImage(
    VkCommandBuffer commandBuffer,
    VkImage image,
    VkImageAspectFlags aspectMask,
    VkImageLayout oldLayout,
    VkImageLayout newLayout)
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
    else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
        newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
    {
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.dstAccessMask = VK_ACCESS_2_NONE;
    }
    else
    {
        throw std::runtime_error("unsupported image transition in RenderPassRecorder");
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}