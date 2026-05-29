#pragma once

#include <vector>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

#include "Buffer.h"
#include "VulkanAllocator.h"
#include "Camera.h"

struct PointLight
{
    glm::vec3 position;
    float intensityCandela;

    glm::vec3 color;
    float radiusMeters;
};

struct DirectionalLight
{
    glm::vec3 direction;
    float illuminanceLux;

    glm::vec3 color;
    float padding;
};

struct LightBufferObject
{
    PointLight lights[4];
    DirectionalLight directionalLight;

    int lightCount = 0;
    int useDirectionalLight = 1;
};

struct LightingCameraBufferObject
{
    glm::vec4 cameraPosition;
    glm::mat4 inverseViewProjection;
};

class LightingSystem
{
public:
    void createBuffers(
        VulkanAllocator& allocator,
        uint32_t maxFramesInFlight);

    void update(
        uint32_t currentFrame,
        const Camera& camera,
        const glm::vec3& directionalLightDirection);

    void cleanup();

    const std::vector<Buffer>& lightBuffers() const { return m_LightBuffers; }
    const std::vector<Buffer>& cameraBuffers() const { return m_CameraBuffers; }

private:
    void updateLightBuffer(uint32_t currentFrame, const glm::vec3& directionalLightDirection);
    void updateCameraBuffer(uint32_t currentFrame, const Camera& camera);

private:
    std::vector<Buffer> m_LightBuffers;
    std::vector<Buffer> m_CameraBuffers;
};