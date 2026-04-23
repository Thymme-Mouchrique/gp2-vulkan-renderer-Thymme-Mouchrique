#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

#include "Buffer.h"
#include "LogicalDevice.h"
#include "PhysicalDevice.h"
#include "Vertex.h"

class Mesh
{
public:
    Mesh() = default;

    Mesh(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        const std::vector<Vertex>& vertices,
        const std::vector<uint32_t>& indices);

    ~Mesh() = default;

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept = default;
    Mesh& operator=(Mesh&& other) noexcept = default;

    void bind(VkCommandBuffer commandBuffer) const;
    void draw(VkCommandBuffer commandBuffer) const;

    uint32_t indexCount() const { return m_IndexCount; }

private:
    void createVertexBuffer(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        const std::vector<Vertex>& vertices);

    void createIndexBuffer(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        const std::vector<uint32_t>& indices);

private:
    Buffer m_VertexBuffer;
    Buffer m_IndexBuffer;

    uint32_t m_IndexCount = 0;
};
