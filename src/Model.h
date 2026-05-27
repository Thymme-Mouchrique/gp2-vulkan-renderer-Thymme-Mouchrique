#pragma once

#include <vulkan/vulkan.h>

#include <memory>
#include <string>
#include <vector>

#include "CommandSystem.h"
#include "LogicalDevice.h"
#include "Mesh.h"
#include "PhysicalDevice.h"
#include "Texture.h"

#include "glm/glm.hpp"

namespace tinygltf
{
    class Model;
}

class Model
{
public:
    Model() = default;

    Model(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator,
        const std::string& gltfPath);

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    Model(Model&&) noexcept = default;
    Model& operator=(Model&&) noexcept = default;

    void draw(VkCommandBuffer commandBuffer, VkPipelineLayout pipelineLayout) const;

    void drawShadow(VkCommandBuffer commandBuffer, VkPipelineLayout pipelineLayout, const glm::mat4& lightViewProj) const;
    const std::vector<Texture*>& textureRefs() const
    {
        return m_TextureRefs;
    }
    const glm::vec3& minBounds() const { return m_MinBounds; }
    const glm::vec3& maxBounds() const { return m_MaxBounds; }

    const glm::mat4& modelMatrix() const { return m_ModelMatrix; };
    void setModelMatrix(const glm::mat4& m) { m_ModelMatrix = m; };
private:
    struct Primitive
    {
        Mesh mesh;

        int albedoTextureIndex = 0;
        int metallicRoughnessTextureIndex = 0;

        int normalTextureIndex = -1;
        bool hasNormalTexture = false;

        float metallicFactor = 1.0f;
        float roughnessFactor = 1.0f;

        bool hasMetallicRoughnessTexture = false;

        bool alphaMasked = false;
        float alphaCutoff = 0.5f;
    };

private:
    void loadFromGltf(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        CommandSystem& commandSystem,
        VulkanAllocator& allocator,
        const std::string& gltfPath);

    int getBaseColorTextureIndex(
        const tinygltf::Model& gltfModel,
        int materialIndex) const;

    int getMetallicRoughnessTextureIndex(
        const tinygltf::Model& gltfModel,
        int materialIndex) const;

    int getNormalTextureIndex( const tinygltf::Model& gltfModel, int materialIndex) const;


private:
    std::vector<Primitive> m_Primitives;

    std::vector<std::unique_ptr<Texture>> m_Textures;
    std::vector<Texture*> m_TextureRefs;

    glm::vec3 m_MinBounds{ std::numeric_limits<float>::max() };
    glm::vec3 m_MaxBounds{ std::numeric_limits<float>::lowest() };

    glm::mat4 m_ModelMatrix{ 1.0f };
};