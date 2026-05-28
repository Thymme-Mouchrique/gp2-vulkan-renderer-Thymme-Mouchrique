#include "Camera.h"
#include "Window.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

void Camera::setRotation(float pitchRadians, float yawRadians)
{
    m_Pitch = pitchRadians;
    m_Yaw = yawRadians;
}

void Camera::updateMovement(Window& window, float deltaTime)
{
    float speed = 5.0f;

    if (glfwGetKey(window.handle(), GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window.handle(), GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS)
    {
        speed *= 0.35f;
    }

    glm::vec3 position = m_Position;

    glm::vec3 forward
    {
        std::cos(m_Yaw),
        0.0f,
        std::sin(m_Yaw)
    };

    forward = glm::normalize(forward);

    glm::vec3 right
    {
        -forward.z,
        0.0f,
        forward.x
    };

    right = glm::normalize(right);

    if (glfwGetKey(window.handle(), GLFW_KEY_W) == GLFW_PRESS)
    {
        position += forward * speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_S) == GLFW_PRESS)
    {
        position -= forward * speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_D) == GLFW_PRESS)
    {
        position += right * speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_A) == GLFW_PRESS)
    {
        position -= right * speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_Q) == GLFW_PRESS)
    {
        position.y += speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_E) == GLFW_PRESS)
    {
        position.y -= speed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetInputMode(window.handle(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    const int focused = glfwGetWindowAttrib(window.handle(), GLFW_FOCUSED);
    const int hovered = glfwGetWindowAttrib(window.handle(), GLFW_HOVERED);

    if (focused &&
        hovered &&
        glfwGetMouseButton(window.handle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        glfwSetInputMode(window.handle(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    m_Position = position;
}

void Camera::updateMouseLook(Window& window)
{
    if (glfwGetInputMode(window.handle(), GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
    {
        m_FirstMouse = true;
        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;

    glfwGetCursorPos(window.handle(), &mouseX, &mouseY);

    if (m_FirstMouse)
    {
        m_LastMouseX = mouseX;
        m_LastMouseY = mouseY;
        m_FirstMouse = false;
    }

    float offsetX = static_cast<float>(mouseX - m_LastMouseX);
    float offsetY = static_cast<float>(m_LastMouseY - mouseY);

    m_LastMouseX = mouseX;
    m_LastMouseY = mouseY;

    const float sensitivity = 0.0025f;

    m_Yaw += offsetX * sensitivity;
    m_Pitch += offsetY * sensitivity;

    const float limit = 1.55f;

    m_Pitch = std::clamp(m_Pitch, -limit, limit);
    
}

void Camera::updateScroll(float scroll)
{
    if (scroll == 0.0f)
    {
        return;
    }

    const float minFov = 1.0f;
    const float maxFov = 160.0f;

    m_Fov -= scroll * 2.0f;
    m_Fov = std::clamp(m_Fov, minFov, maxFov);
}

void Camera::updateProjection(float aspectRatio)
{
    m_Projection = glm::perspective(
        glm::radians(m_Fov),
        aspectRatio,
        0.1f,
        10000.0f);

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

float Camera::exposure() const
{
    // EV100 = exp value at ISO 100 
    const float ev100 = std::log2((m_Aperture * m_Aperture) / m_ShutterSpeed * 100.0f / m_ISO);

    return 1.0f / (1.2f * std::pow(2.0f, ev100));
}