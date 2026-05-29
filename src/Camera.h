#pragma once

#include <glm/glm.hpp>

class Window;

class Camera
{
public:
    Camera() = default;

    void setPosition(const glm::vec3& position) { m_Position = position; }
    void setRotation(float pitchRadians, float yawRadians);

    void updateMovement(Window& window, float deltaTime);
    void updateMouseLook(Window& window);
    void updateScroll(float scroll);
    void updateProjection(float aspectRatio);

    glm::vec3 position() const { return m_Position; }
    float pitch() const { return m_Pitch; }
    float yaw() const { return m_Yaw; }

    void setFov(float fovDegrees) { m_Fov = fovDegrees; }
    float fov() const { return m_Fov; }

    glm::mat4 view() const;
    glm::mat4 projection() const { return m_Projection; }

    float aperture() const { return m_Aperture; }
    float shutterSpeed() const { return m_ShutterSpeed; }
    float iso() const { return m_ISO; }
    float exposure() const;
private:
    glm::vec3 m_Position{ 0.0f, 1.0f, 0.0f };

    float m_Pitch = 0.0f;
    float m_Yaw = 0.0f;

    float m_Fov = 60.0f;

    float m_Aperture = 2.8f;
    float m_ShutterSpeed = 1.0f / 30.0f;
    float m_ISO = 1600.f;

    bool m_FirstMouse = true;
    double m_LastMouseX = 0.0;
    double m_LastMouseY = 0.0;

    glm::mat4 m_Projection{ 1.0f };
};