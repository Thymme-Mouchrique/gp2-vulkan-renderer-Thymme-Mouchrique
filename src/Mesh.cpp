#include "Mesh.h"

#include <stdexcept>

Mesh::Mesh(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    const std::vector<Vertex>& vertices,
    const std::vector<uint32_t>& indices)
{
    if (vertices.empty())
    {
        throw std::runtime_error("mesh has no vertices");
    }

    if (indices.empty())
    {
        throw std::runtime_error("mesh has no indices");
    }

    createVertexBuffer(physicalDevice, logicalDevice, vertices);
    createIndexBuffer(physicalDevice, logicalDevice, indices);

    m_IndexCount = static_cast<uint32_t>(indices.size());
}

void Mesh::createVertexBuffer(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    const std::vector<Vertex>& vertices)
{
    VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

    m_VertexBuffer = Buffer(
        physicalDevice,
        logicalDevice,
        bufferSize,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    m_VertexBuffer.write(vertices.data(), bufferSize);
}

void Mesh::createIndexBuffer(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    const std::vector<uint32_t>& indices)
{
    VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();

    m_IndexBuffer = Buffer(
        physicalDevice,
        logicalDevice,
        bufferSize,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    m_IndexBuffer.write(indices.data(), bufferSize);
}

void Mesh::bind(VkCommandBuffer commandBuffer) const
{
    VkBuffer vertexBuffers[] = { m_VertexBuffer.handle() };
    VkDeviceSize offsets[] = { 0 };

    vkCmdBindVertexBuffers(
        commandBuffer,
        0,
        1,
        vertexBuffers,
        offsets);

    vkCmdBindIndexBuffer(
        commandBuffer,
        m_IndexBuffer.handle(),
        0,
        VK_INDEX_TYPE_UINT32);
}

void Mesh::draw(VkCommandBuffer commandBuffer) const
{
    vkCmdDrawIndexed(
        commandBuffer,
        m_IndexCount,
        1,
        0,
        0,
        0);
}
