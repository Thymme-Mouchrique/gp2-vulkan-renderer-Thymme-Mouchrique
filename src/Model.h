#pragma once

#include <vulkan/vulkan.h>

#include <memory>
#include <string>
#include <vector>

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
        VkCommandPool commandPool,
        const std::string& gltfPath);

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    Model(Model&&) noexcept = default;
    Model& operator=(Model&&) noexcept = default;

    void draw(VkCommandBuffer commandBuffer, VkPipelineLayout pipelineLayout) const;

    const std::vector<Texture*>& textureRefs() const { return m_TextureRefs; }

private:
    struct Primitive
    {
        Mesh mesh;
        int textureIndex = 0;
    };

private:
    void loadFromGltf(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkCommandPool commandPool,
        const std::string& gltfPath);

    void loadTextures(
        PhysicalDevice& physicalDevice,
        LogicalDevice& logicalDevice,
        VkCommandPool commandPool,
        const std::string& directory);

    int getBaseColorTextureIndex(
        const tinygltf::Model& gltfModel,
        int materialIndex) const;

private:
    std::vector<Primitive> m_Primitives;

    std::vector<std::unique_ptr<Texture>> m_Textures;
    std::vector<Texture*> m_TextureRefs;
};
