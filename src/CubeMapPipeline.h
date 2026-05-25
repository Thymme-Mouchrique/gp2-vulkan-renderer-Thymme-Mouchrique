#pragma once

#include <vulkan/vulkan.h>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "LogicalDevice.h"

class CubeMapPipeline
{
public:
    CubeMapPipeline() = default;

    CubeMapPipeline(
        LogicalDevice& logicalDevice,
        VkFormat colorFormat,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    ~CubeMapPipeline();

    CubeMapPipeline(const CubeMapPipeline&) = delete;
    CubeMapPipeline& operator=(const CubeMapPipeline&) = delete;

    CubeMapPipeline(CubeMapPipeline&& other) noexcept;
    CubeMapPipeline& operator=(CubeMapPipeline&& other) noexcept;

    VkPipeline handle() const { return m_GraphicsPipeline; }
    VkPipelineLayout layout() const { return m_PipelineLayout; }
    VkDescriptorSetLayout descriptorSetLayout() const
    {
        return m_DescriptorSetLayout;
    }

private:
    struct PushConstants
    {
        int faceIndex;
    };

private:
    void cleanup();

    void createDescriptorSetLayout();

    void createGraphicsPipeline(
        VkFormat colorFormat,
        const std::string& vertexShaderPath,
        const std::string& fragmentShaderPath);

    static std::vector<char> readFile(
        const std::string& filename);

    VkShaderModule createShaderModule(
        const std::vector<char>& code);

private:
    LogicalDevice* m_LogicalDevice = nullptr;

    VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;
};