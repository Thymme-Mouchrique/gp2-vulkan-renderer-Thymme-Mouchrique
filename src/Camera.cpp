#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

void Camera::setPerspective(float fovRadians, float aspectRatio, float nearPlane, float farPlane)
{
    m_Projection = glm::perspective(fovRadians, aspectRatio, nearPlane, farPlane);

    // Vulkan clip coordinates have inverted Y compared to opengl 
    m_Projection[1][1] *= -1.0f;
}

glm::mat4 Camera::view() const
{
    glm::vec3 direction{};
    direction.x = std::cos(m_Yaw) * std::cos(m_Pitch);
    direction.y = std::sin(m_Pitch);
    direction.z = std::sin(m_Yaw) * std::cos(m_Pitch);

    return glm::lookAt(
        m_Position,
        m_Position + glm::normalize(direction),
        glm::vec3{ 0.0f, 1.0f, 0.0f });
}
