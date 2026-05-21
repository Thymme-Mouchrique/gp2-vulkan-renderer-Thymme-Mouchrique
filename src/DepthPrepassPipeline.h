#pragma once

#include <vulkan/vulkan.h>
#include <string>
#include <vector>

#include "LogicalDevice.h"
#include "SwapChain.h"

class DepthPrepassPipeline
{
public:
    DepthPrepassPipeline() = default;

    DepthPrepassPipeline(
        LogicalDevice& logicalDevice,
        SwapChain& swapChain,
        VkDescriptorSetLayout descriptorSetLayout,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    ~DepthPrepassPipeline();

    DepthPrepassPipeline(const DepthPrepassPipeline&) = delete;
    DepthPrepassPipeline& operator=(const DepthPrepassPipeline&) = delete;

    DepthPrepassPipeline(DepthPrepassPipeline&& other) noexcept;
    DepthPrepassPipeline& operator=(DepthPrepassPipeline&& other) noexcept;

    VkPipelineLayout layout() const { return m_PipelineLayout; }
    VkPipeline handle() const { return m_GraphicsPipeline; }

    void recreate(
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

private:
    void cleanup();

    void createGraphicsPipeline(
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    static std::vector<char> readFile(const std::string& filename);
    VkShaderModule createShaderModule(const std::vector<char>& code);

private:
    LogicalDevice* m_LogicalDevice = nullptr;
    VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;

    VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;
};