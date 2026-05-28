#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>

#include "CommandSystem.h"
#include "CubeMapDescriptorManager.h"
#include "CubeMapPipeline.h"
#include "Image.h"
#include "LogicalDevice.h"
#include "PhysicalDevice.h"
#include "Texture.h"
#include "VulkanAllocator.h"

class IBLSystem final
{
public:
    IBLSystem() = default;

    IBLSystem(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator);

    IBLSystem(const IBLSystem&) = delete;
    IBLSystem& operator=(const IBLSystem&) = delete;

    IBLSystem(IBLSystem&&) noexcept = default;
    IBLSystem& operator=(IBLSystem&&) noexcept = default;

    void create(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator);

    void cleanup();

    Image& environmentMap();
    Image& irradianceMap();

    const Image& environmentMap() const;
    const Image& irradianceMap() const;

private:
    static constexpr uint32_t ENVIRONMENT_CUBEMAP_SIZE = 2048;
    static constexpr uint32_t IRRADIANCE_CUBEMAP_SIZE = 64;

private:
    void createResources();
    void createPipelines();
    void createDescriptors();
    void bake();

    void renderEquirectangularToCubeMap();
    void renderIrradianceMap();

    void renderToCubeMap(
        Image& targetCubeMap,
        CubeMapPipeline& pipeline,
        CubeMapDescriptorManager& descriptorManager,
        uint32_t resolution);

private:
    PhysicalDevice* m_PhysicalDevice = nullptr;
    LogicalDevice* m_LogicalDevice = nullptr;
    CommandSystem* m_CommandSystem = nullptr;
    VulkanAllocator* m_Allocator = nullptr;

private:
    std::unique_ptr<Texture> m_EnvironmentHDR;
    std::unique_ptr<Image> m_EnvironmentCubeMap;
    std::unique_ptr<Image> m_IrradianceMap;

private:
    CubeMapPipeline m_EnvironmentCubeMapPipeline;
    CubeMapPipeline m_IrradiancePipeline;

private:
    CubeMapDescriptorManager m_EnvironmentCubeMapDescriptorManager;
    CubeMapDescriptorManager m_IrradianceDescriptorManager;
};