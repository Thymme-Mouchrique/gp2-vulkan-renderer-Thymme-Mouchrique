#include "Model.h"

#include <cstdint>
#include <filesystem>
#include <stdexcept>

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_IMAGE_WRITE
#include <tiny_gltf.h>

VkFormat getTextureFormatForGltfTexture(
    const tinygltf::Model& gltfModel,
    int textureIndex)
{
    for (const tinygltf::Material& material : gltfModel.materials)
    {
        if (material.pbrMetallicRoughness.baseColorTexture.index == textureIndex)
        {
            return VK_FORMAT_R8G8B8A8_SRGB;
        }

        if (material.pbrMetallicRoughness.metallicRoughnessTexture.index == textureIndex)
        {
            return VK_FORMAT_R8G8B8A8_UNORM;
        }

        if (material.normalTexture.index == textureIndex)
        {
            return VK_FORMAT_R8G8B8A8_UNORM;
        }
    }

    return VK_FORMAT_R8G8B8A8_SRGB;
}

namespace
{
    struct PushConstantData
    {
        float scale = 1.0f;

        int albedoTextureIndex = 0;
        int metallicRoughnessTextureIndex = 0;
        int normalTextureIndex = 0;

        float metallicFactor = 1.0f;
        float roughnessFactor = 1.0f;

        int hasMetallicRoughnessTexture = 0;
        int hasNormalTexture = 0;
    };

    template<typename T>
    const T* getAccessorData(
        const tinygltf::Model& model,
        const tinygltf::Accessor& accessor)
    {
        const tinygltf::BufferView& view =
            model.bufferViews[accessor.bufferView];

        const tinygltf::Buffer& buffer =
            model.buffers[view.buffer];

        const size_t offset = view.byteOffset + accessor.byteOffset;

        return reinterpret_cast<const T*>(buffer.data.data() + offset);
    }

    std::string getDirectory(const std::string& path)
    {
        return std::filesystem::path(path).parent_path().string();
    }

    std::string joinPath(const std::string& a, const std::string& b)
    {
        return (std::filesystem::path(a) / b).string();
    }

    static bool LoadImageDataStub(
        tinygltf::Image*,
        const int,
        std::string*,
        std::string*,
        int,
        int,
        const unsigned char*,
        int,
        void*)
    {
        return true;
    }
}

Model::Model(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator,
    const std::string& gltfPath)
{
    loadFromGltf(
        physicalDevice,
        logicalDevice,
        commandSystem,
        allocator,
        gltfPath);
}

void Model::loadFromGltf(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    CommandSystem& commandSystem,
    VulkanAllocator& allocator,
    const std::string& gltfPath)
{
    tinygltf::TinyGLTF loader;
    loader.SetImageLoader(LoadImageDataStub, nullptr);

    tinygltf::Model gltfModel;
    std::string error;
    std::string warning;

    bool loaded = false;

    if (gltfPath.ends_with(".glb"))
    {
        loaded = loader.LoadBinaryFromFile(
            &gltfModel,
            &error,
            &warning,
            gltfPath);
    }
    else
    {
        loaded = loader.LoadASCIIFromFile(
            &gltfModel,
            &error,
            &warning,
            gltfPath);
    }

    if (!loaded)
    {
        throw std::runtime_error(
            "failed to load glTF model: " + gltfPath + " " + error);
    }

    const std::string directory = getDirectory(gltfPath);

    m_Textures.push_back(std::make_unique<Texture>(
        physicalDevice,
        logicalDevice,
        commandSystem,
        allocator,
        std::string(TEXTURE_DIR) + "/texture.jpg"));

    m_TextureRefs.push_back(m_Textures.back().get());

    for (size_t textureIndex = 0; textureIndex < gltfModel.textures.size(); textureIndex++)
    {
        const tinygltf::Texture& gltfTexture = gltfModel.textures[textureIndex];

        const VkFormat textureFormat = getTextureFormatForGltfTexture(gltfModel, static_cast<int>(textureIndex));

        if (gltfTexture.source < 0)
        {
            continue;
        }

        const tinygltf::Image& image =
            gltfModel.images[gltfTexture.source];

        if (!image.image.empty())
        {
            m_Textures.push_back(std::make_unique<Texture>(
                physicalDevice,
                logicalDevice,
                commandSystem,
                allocator,
                image.image.data(),
                image.width,
                image.height,
                image.component,
                textureFormat));
        }
        else if (!image.uri.empty())
        {
            const std::string texturePath =
                joinPath(directory, image.uri);

            m_Textures.push_back(std::make_unique<Texture>(
                physicalDevice,
                logicalDevice,
                commandSystem,
                allocator,
                texturePath,
                textureFormat));
        }

        if (!m_Textures.empty())
        {
            m_TextureRefs.push_back(m_Textures.back().get());
        }
    }

    for (const tinygltf::Mesh& gltfMesh : gltfModel.meshes)
    {
        for (const tinygltf::Primitive& primitive : gltfMesh.primitives)
        {
            if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
            {
                continue;
            }

            if (!primitive.attributes.contains("POSITION"))
            {
                continue;
            }

            const tinygltf::Accessor& posAccessor =
                gltfModel.accessors[primitive.attributes.at("POSITION")];

            const float* positions =
                getAccessorData<float>(gltfModel, posAccessor);

            const float* uvs = nullptr;

            if (primitive.attributes.contains("TEXCOORD_0"))
            {
                const tinygltf::Accessor& uvAccessor =
                    gltfModel.accessors[primitive.attributes.at("TEXCOORD_0")];

                uvs = getAccessorData<float>(gltfModel, uvAccessor);
            }

            const float* normals = nullptr;

            if (primitive.attributes.contains("NORMAL"))
            {
                const tinygltf::Accessor& normalAccessor =
                    gltfModel.accessors[primitive.attributes.at("NORMAL")];

                normals = getAccessorData<float>(gltfModel, normalAccessor);
            }

            const float* tangents = nullptr;

            if (primitive.attributes.contains("TANGENT"))
            {
                const tinygltf::Accessor& tangentAccessor =
                    gltfModel.accessors[primitive.attributes.at("TANGENT")];

                tangents = getAccessorData<float>(gltfModel, tangentAccessor);
            }

            std::vector<Vertex> vertices;
            vertices.reserve(posAccessor.count);

            for (size_t i = 0; i < posAccessor.count; i++)
            {
                Vertex v{};

                v.pos[0] = positions[i * 3 + 0];
                v.pos[1] = positions[i * 3 + 1];
                v.pos[2] = positions[i * 3 + 2];

                v.color[0] = 1.0f;
                v.color[1] = 1.0f;
                v.color[2] = 1.0f;

                if (uvs)
                {
                    v.uv[0] = uvs[i * 2 + 0];
                    v.uv[1] = uvs[i * 2 + 1];
                }
                else
                {
                    v.uv[0] = 0.0f;
                    v.uv[1] = 0.0f;
                }

                if (normals)
                {
                    v.normal[0] = normals[i * 3 + 0];
                    v.normal[1] = normals[i * 3 + 1];
                    v.normal[2] = normals[i * 3 + 2];
                }
                else
                {
                    v.normal[0] = 0.0f;
                    v.normal[1] = 0.0f;
                    v.normal[2] = 1.0f;
                }

                if (tangents)
                {
                    v.tangent[0] = tangents[i * 4 + 0];
                    v.tangent[1] = tangents[i * 4 + 1];
                    v.tangent[2] = tangents[i * 4 + 2];
                    v.tangent[3] = tangents[i * 4 + 3];
                }
                else
                {
                    v.tangent[0] = 1.0f;
                    v.tangent[1] = 0.0f;
                    v.tangent[2] = 0.0f;
                    v.tangent[3] = 1.0f;
                }

                vertices.push_back(v);
            }

            std::vector<uint32_t> indices;

            if (primitive.indices >= 0)
            {
                const tinygltf::Accessor& indexAccessor =
                    gltfModel.accessors[primitive.indices];

                const unsigned char* data =
                    reinterpret_cast<const unsigned char*>(
                        getAccessorData<unsigned char>(
                            gltfModel,
                            indexAccessor));

                indices.reserve(indexAccessor.count);

                for (size_t i = 0; i < indexAccessor.count; i++)
                {
                    switch (indexAccessor.componentType)
                    {
                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                        indices.push_back(
                            reinterpret_cast<const uint16_t*>(data)[i]);
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                        indices.push_back(
                            reinterpret_cast<const uint32_t*>(data)[i]);
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                        indices.push_back(
                            reinterpret_cast<const uint8_t*>(data)[i]);
                        break;

                    default:
                        throw std::runtime_error(
                            "unsupported glTF index component type");
                    }
                }
            }
            else
            {
                for (uint32_t i = 0;
                    i < static_cast<uint32_t>(vertices.size());
                    i++)
                {
                    indices.push_back(i);
                }
            }

            Primitive out{};

            out.mesh = Mesh(
                allocator,
                vertices,
                indices);

            out.albedoTextureIndex =
                getBaseColorTextureIndex(gltfModel, primitive.material);

            out.metallicRoughnessTextureIndex =
                getMetallicRoughnessTextureIndex(
                    gltfModel,
                    primitive.material);

            if (primitive.material >= 0)
            {
                const tinygltf::Material& material =
                    gltfModel.materials[primitive.material];

                out.metallicFactor =
                    static_cast<float>(
                        material.pbrMetallicRoughness.metallicFactor);

                out.roughnessFactor =
                    static_cast<float>(
                        material.pbrMetallicRoughness.roughnessFactor);
            }

            out.hasMetallicRoughnessTexture =
                out.metallicRoughnessTextureIndex >= 0;

            out.normalTextureIndex =
                getNormalTextureIndex(
                    gltfModel,
                    primitive.material);

            out.hasNormalTexture =
                out.normalTextureIndex >= 0;

            m_Primitives.push_back(std::move(out));
        }
    }
}


int Model::getBaseColorTextureIndex(
    const tinygltf::Model& gltfModel,
    int materialIndex) const
{
    if (materialIndex < 0)
    {
        return 0;
    }

    const tinygltf::Material& material =
        gltfModel.materials[materialIndex];

    if (material.pbrMetallicRoughness.baseColorTexture.index < 0)
    {
        return 0;
    }

    return material.pbrMetallicRoughness.baseColorTexture.index + 1;
}

void Model::draw(
    VkCommandBuffer commandBuffer,
    VkPipelineLayout pipelineLayout) const
{
    for (const Primitive& primitive : m_Primitives)
    {
        PushConstantData push{};

        push.scale = 0.01f;

        push.albedoTextureIndex =
            primitive.albedoTextureIndex;

        push.metallicRoughnessTextureIndex =
            primitive.metallicRoughnessTextureIndex;

        push.metallicFactor =
            primitive.metallicFactor;

        push.roughnessFactor =
            primitive.roughnessFactor;

        push.hasMetallicRoughnessTexture =
            primitive.hasMetallicRoughnessTexture ? 1 : 0;

        push.normalTextureIndex = primitive.normalTextureIndex;
        push.hasNormalTexture = primitive.hasNormalTexture ? 1 : 0;

        vkCmdPushConstants(
            commandBuffer,
            pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(PushConstantData),
            &push);

        primitive.mesh.bind(commandBuffer);
        primitive.mesh.draw(commandBuffer);
    }
}

int Model::getMetallicRoughnessTextureIndex(
    const tinygltf::Model& gltfModel,
    int materialIndex) const
{
    if (materialIndex < 0)
    {
        return -1;
    }

    const tinygltf::Material& material =
        gltfModel.materials[materialIndex];

    if (material.pbrMetallicRoughness
        .metallicRoughnessTexture.index < 0)
    {
        return -1;
    }

    return material.pbrMetallicRoughness
        .metallicRoughnessTexture.index + 1;
}

int Model::getNormalTextureIndex( const tinygltf::Model& gltfModel,int materialIndex) const
{
    if (materialIndex < 0)
    {
        return -1;
    }

    const tinygltf::Material& material =
        gltfModel.materials[materialIndex];

    if (material.normalTexture.index < 0)
    {
        return -1;
    }

    return material.normalTexture.index + 1;
}