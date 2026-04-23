#pragma once

#include <vulkan/vulkan.h>
#include <string>
#include <vector>

#include "LogicalDevice.h"
#include "SwapChain.h"

class Pipeline
{
public:
    static constexpr uint32_t MAX_TEXTURES = 128;

    Pipeline() = default;

    Pipeline(
        LogicalDevice& logicalDevice,
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    ~Pipeline();

    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    Pipeline(Pipeline&& other) noexcept;
    Pipeline& operator=(Pipeline&& other) noexcept;

    VkRenderPass renderPass() const { return m_RenderPass; }
    VkPipelineLayout layout() const { return m_PipelineLayout; }
    VkPipeline handle() const { return m_GraphicsPipeline; }
    VkDescriptorSetLayout descriptorSetLayout() const { return m_DescriptorSetLayout; }

    void recreate(
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

private:
    void cleanup();

    void createRenderPass(SwapChain& swapChain);
    void createDescriptorSetLayout();
    void createGraphicsPipeline(
        SwapChain& swapChain,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    static std::vector<char> readFile(const std::string& filename);
    VkShaderModule createShaderModule(const std::vector<char>& code);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkRenderPass m_RenderPass = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;
};
