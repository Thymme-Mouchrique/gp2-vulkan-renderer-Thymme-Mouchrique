#include "LightingSystem.h"

void LightingSystem::createBuffers(VulkanAllocator& allocator, uint32_t maxFramesInFlight)
{
    m_LightBuffers.clear();
    m_CameraBuffers.clear();

    m_LightBuffers.reserve(maxFramesInFlight);
    m_CameraBuffers.reserve(maxFramesInFlight);

    for (uint32_t i = 0; i < maxFramesInFlight; i++)
    {
        Buffer lightBuffer(
            allocator,
            sizeof(LightBufferObject),
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT);

        lightBuffer.map();

        m_LightBuffers.push_back(std::move(lightBuffer));

        Buffer cameraBuffer(
            allocator,
            sizeof(LightingCameraBufferObject),
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT);

        cameraBuffer.map();

        m_CameraBuffers.push_back(std::move(cameraBuffer));
    }
}

void LightingSystem::update(uint32_t currentFrame, const Camera& camera, const glm::vec3& directionalLightDirection)
{
    updateLightBuffer(currentFrame, directionalLightDirection);
    updateCameraBuffer(currentFrame, camera);
}

void LightingSystem::cleanup()
{
    m_CameraBuffers.clear();
    m_LightBuffers.clear();
}

void LightingSystem::updateLightBuffer(uint32_t currentFrame, const glm::vec3& directionalLightDirection)
{
    /*LightBufferObject lightBuffer{};

    lightBuffer.lightCount = 4;
    lightBuffer.useDirectionalLight = 1;

    lightBuffer.lights[0].position = glm::vec4(0.0f, 4.0f, 0.0f, 1.0f);
    lightBuffer.lights[0].color = glm::vec4(20.0f, 12.0f, 8.0f, 1.0f);

    lightBuffer.lights[1].position = glm::vec4(4.0f, 2.0f, 0.0f, 1.0f);
    lightBuffer.lights[1].color = glm::vec4(8.0f, 12.0f, 20.0f, 1.0f);

    lightBuffer.lights[2].position = glm::vec4(-4.0f, 2.0f, 0.0f, 1.0f);
    lightBuffer.lights[2].color = glm::vec4(20.0f, 8.0f, 8.0f, 1.0f);

    lightBuffer.lights[3].position = glm::vec4(0.0f, 2.0f, 4.0f, 1.0f);
    lightBuffer.lights[3].color = glm::vec4(8.0f, 20.0f, 8.0f, 1.0f);

    lightBuffer.directionalLight.direction =
        glm::vec4(glm::normalize(glm::vec3(-0.577f, -0.577f, -0.577f)), 0.0f);

    lightBuffer.directionalLight.color =
        glm::vec4(1.5f, 1.45f, 1.35f, 1.0f);*/


    LightBufferObject lightBuffer{};

    lightBuffer.lightCount = 1;
    lightBuffer.lights[0].position = glm::vec4(9.0f, 2.0f, 0.0f, 1.0f);
    lightBuffer.lights[0].color = glm::vec4(20.0f, 14.0f, 8.0f, 1.0f);

    lightBuffer.useDirectionalLight = 1;
    lightBuffer.directionalLight.direction =glm::vec4(glm::normalize(glm::vec3(-0.45f, -5.40f, -0.80f)), 0.0f);

    lightBuffer.directionalLight.color = glm::vec4(18.0f, 16.5f, 14.0f, 1.0f);

    m_LightBuffers[currentFrame].write(&lightBuffer, sizeof(lightBuffer));
}

void LightingSystem::updateCameraBuffer(
    uint32_t currentFrame,
    const Camera& camera)
{
    LightingCameraBufferObject cameraBuffer{};

    cameraBuffer.cameraPosition = glm::vec4(camera.position(), 1.0f);

    cameraBuffer.inverseViewProjection = glm::inverse(camera.projection() * camera.view());

    m_CameraBuffers[currentFrame].write(&cameraBuffer, sizeof(cameraBuffer));
}