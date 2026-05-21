#pragma once

#include <vulkan/vulkan.h>
#include <string>
#include <vector>

#include "LogicalDevice.h"
#include "SwapChain.h"

class ToneMappingPipeline
{
public:
    ToneMappingPipeline() = default;

    ToneMappingPipeline(
        LogicalDevice& logicalDevice,
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    ~ToneMappingPipeline();

    ToneMappingPipeline(const ToneMappingPipeline&) = delete;
    ToneMappingPipeline& operator=(const ToneMappingPipeline&) = delete;

    ToneMappingPipeline(ToneMappingPipeline&& other) noexcept;
    ToneMappingPipeline& operator=(ToneMappingPipeline&& other) noexcept;

    VkPipelineLayout layout() const { return m_PipelineLayout; }
    VkPipeline handle() const { return m_GraphicsPipeline; }
    VkDescriptorSetLayout descriptorSetLayout() const { return m_DescriptorSetLayout; }

    void recreate(
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

private:
    void cleanup();

    void createDescriptorSetLayout();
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