#include "DepthPrepassPipeline.h"

#include <array>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "RendererTypes.h"

#include "Vertex.h"


DepthPrepassPipeline::DepthPrepassPipeline(
    LogicalDevice& logicalDevice,
    SwapChain& swapChain,
    VkDescriptorSetLayout descriptorSetLayout,
    const std::string& vertexShaderPath,
    const std::string& fragmentShaderPath,
    bool enableDepthBias,
    uint32_t pushConstantSize,
    VkCullModeFlags cullMode)
    : m_LogicalDevice(&logicalDevice),
    m_DescriptorSetLayout(descriptorSetLayout),
    m_EnableDepthBias(enableDepthBias),
    m_PushConstantSize(pushConstantSize),
    m_CullMode(cullMode)
{
    createGraphicsPipeline(swapChain, vertexShaderPath, fragmentShaderPath);
}

DepthPrepassPipeline::~DepthPrepassPipeline()
{
    cleanup();
}

DepthPrepassPipeline::DepthPrepassPipeline(
    DepthPrepassPipeline&& other) noexcept
{
    *this = std::move(other);
}

DepthPrepassPipeline& DepthPrepassPipeline::operator=(
    DepthPrepassPipeline&& other) noexcept
{
    if (this != &other)
    {
        cleanup();

        m_LogicalDevice = other.m_LogicalDevice;
        m_DescriptorSetLayout = other.m_DescriptorSetLayout;
        m_PipelineLayout = other.m_PipelineLayout;
        m_GraphicsPipeline = other.m_GraphicsPipeline;
		m_EnableDepthBias = other.m_EnableDepthBias;
        m_PushConstantSize = other.m_PushConstantSize;
        m_CullMode = other.m_CullMode;

        other.m_LogicalDevice = nullptr;
        other.m_DescriptorSetLayout = VK_NULL_HANDLE;
        other.m_PipelineLayout = VK_NULL_HANDLE;
        other.m_GraphicsPipeline = VK_NULL_HANDLE;
        other.m_EnableDepthBias = false;
        other.m_PushConstantSize = 0;
		other.m_CullMode = VK_CULL_MODE_BACK_BIT;
    }

    return *this;
}

void DepthPrepassPipeline::cleanup()
{
    if (!m_LogicalDevice)
    {
        return;
    }

    if (m_GraphicsPipeline != VK_NULL_HANDLE)
    {
        vkDestroyPipeline(
            m_LogicalDevice->handle(),
            m_GraphicsPipeline,
            nullptr);

        m_GraphicsPipeline = VK_NULL_HANDLE;
    }

    if (m_PipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(
            m_LogicalDevice->handle(),
            m_PipelineLayout,
            nullptr);

        m_PipelineLayout = VK_NULL_HANDLE;
    }
}

void DepthPrepassPipeline::recreate(
    SwapChain& swapChain,
    const std::string& vertexShaderPath,
    const std::string& fragmentShaderPath,
    bool enableDepthBias,
    VkCullModeFlags cullMode)
{
    m_EnableDepthBias = enableDepthBias;
    m_CullMode = cullMode;

    if (m_GraphicsPipeline != VK_NULL_HANDLE)
    {
        vkDestroyPipeline(m_LogicalDevice->handle(), m_GraphicsPipeline, nullptr);
        m_GraphicsPipeline = VK_NULL_HANDLE;
    }

    if (m_PipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(m_LogicalDevice->handle(), m_PipelineLayout, nullptr);
        m_PipelineLayout = VK_NULL_HANDLE;
    }

    createGraphicsPipeline(swapChain, vertexShaderPath, fragmentShaderPath);
}

void DepthPrepassPipeline::createGraphicsPipeline(
    SwapChain& swapChain,
    const std::string& vertexShaderPath,
    const std::string& fragmentShaderPath)
{
    const std::vector<char> vertShaderCode = readFile(vertexShaderPath);
    const std::vector<char> fragShaderCode = readFile(fragmentShaderPath);

    VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
    VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);

    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] =
    {
        vertShaderStageInfo,
        fragShaderStageInfo
    };

    auto bindingDescription = Vertex::getBindingDescription();

    std::array<VkVertexInputAttributeDescription, 2> attributes{};

    attributes[0].binding = 0;
    attributes[0].location = 0;
    attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[0].offset = offsetof(Vertex, pos);

    attributes[1].binding = 0;
    attributes[1].location = 1;
    attributes[1].format = VK_FORMAT_R32G32_SFLOAT;
    attributes[1].offset = offsetof(Vertex, uv);

    const uint32_t attributeCount = static_cast<uint32_t>(attributes.size());

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = attributeCount;
    vertexInputInfo.pVertexAttributeDescriptions = attributes.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkDynamicState dynamicStates[] =
    {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = m_CullMode;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = m_EnableDepthBias ? VK_TRUE : VK_FALSE;
    rasterizer.depthBiasConstantFactor = m_EnableDepthBias ? 0.05f : 0.0f;
    rasterizer.depthBiasSlopeFactor = m_EnableDepthBias ? 1.75f : 0.0f;
    rasterizer.depthBiasClamp = 0.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = m_PushConstantSize;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_DescriptorSetLayout;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(
        m_LogicalDevice->handle(),
        &pipelineLayoutInfo,
        nullptr,
        &m_PipelineLayout) != VK_SUCCESS)
    {
        vkDestroyShaderModule(m_LogicalDevice->handle(), fragShaderModule, nullptr);
        vkDestroyShaderModule(m_LogicalDevice->handle(), vertShaderModule, nullptr);

        throw std::runtime_error("failed to create depth prepass pipeline layout");
    }

    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;

    VkPipelineRenderingCreateInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    renderingInfo.colorAttachmentCount = 0;
    renderingInfo.pColorAttachmentFormats = nullptr;
    renderingInfo.depthAttachmentFormat = depthFormat;
    renderingInfo.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 0;
    colorBlending.pAttachments = nullptr;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext = &renderingInfo;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.layout = m_PipelineLayout;
    pipelineInfo.renderPass = VK_NULL_HANDLE;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
    pipelineInfo.basePipelineIndex = -1;
    pipelineInfo.pDynamicState = &dynamicState;

    if (vkCreateGraphicsPipelines(
        m_LogicalDevice->handle(),
        VK_NULL_HANDLE,
        1,
        &pipelineInfo,
        nullptr,
        &m_GraphicsPipeline) != VK_SUCCESS)
    {
        vkDestroyShaderModule(m_LogicalDevice->handle(), fragShaderModule, nullptr);
        vkDestroyShaderModule(m_LogicalDevice->handle(), vertShaderModule, nullptr);

        throw std::runtime_error("failed to create depth prepass graphics pipeline");
    }

    vkDestroyShaderModule(m_LogicalDevice->handle(), fragShaderModule, nullptr);
    vkDestroyShaderModule(m_LogicalDevice->handle(), vertShaderModule, nullptr);
}

std::vector<char> DepthPrepassPipeline::readFile(
    const std::string& filename)
{
    std::ifstream file(filename, std::ios::ate | std::ios::binary);

    if (!file.is_open())
    {
        throw std::runtime_error("failed to open file: " + filename);
    }

    const size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<char> buffer(fileSize);

    file.seekg(0);
    file.read(buffer.data(), static_cast<std::streamsize>(fileSize));
    file.close();

    return buffer;
}

VkShaderModule DepthPrepassPipeline::createShaderModule(const std::vector<char>& code)
{
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule = VK_NULL_HANDLE;

    if (vkCreateShaderModule(
        m_LogicalDevice->handle(),
        &createInfo,
        nullptr,
        &shaderModule) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create depth prepass shader module");
    }

    return shaderModule;
}