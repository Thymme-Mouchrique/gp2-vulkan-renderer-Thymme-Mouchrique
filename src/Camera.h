#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera() = default;

    void setPosition(const glm::vec3& position) { m_Position = position; }
    void setRotation(float pitchRadians, float yawRadians)
    {
        m_Pitch = pitchRadians;
        m_Yaw = yawRadians;
    }
    glm::vec3 position() const { return m_Position; }
    float pitch() const { return m_Pitch; }
    float yaw() const { return m_Yaw; }
    void setPerspective(float fovRadians, float aspectRatio, float nearPlane, float farPlane);

    glm::mat4 view() const;
    glm::mat4 projection() const { return m_Projection; }

	glm::vec3 GetPosition() const { return m_Position; }
private:
    glm::vec3 m_Position{ 0.0f, 0.0f, 2.0f };

    float m_Pitch = 0.0f;
    float m_Yaw = 0.0f;

    glm::mat4 m_Projection{ 1.0f };
};
