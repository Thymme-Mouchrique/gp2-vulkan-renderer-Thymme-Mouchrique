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

    const std::vector<Texture*>& textureRefs() const
    {
        return m_TextureRefs;
    }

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
};