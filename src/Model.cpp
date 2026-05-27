#include "Model.h"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
#include <functional>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_IMAGE_WRITE
#include <tiny_gltf.h>

#include "RendererTypes.h"

namespace
{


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

    const unsigned char* getAccessorElementPointer(
        const tinygltf::Model& model,
        const tinygltf::Accessor& accessor,
        size_t index)
    {
        if (accessor.bufferView < 0)
        {
            throw std::runtime_error("glTF accessor has no buffer view");
        }

        const tinygltf::BufferView& view =
            model.bufferViews[accessor.bufferView];

        const tinygltf::Buffer& buffer =
            model.buffers[view.buffer];

        const size_t stride =
            accessor.ByteStride(view);

        const size_t offset =
            view.byteOffset +
            accessor.byteOffset +
            index * stride;

        return buffer.data.data() + offset;
    }

    template<typename T>
    T readScalarAccessorElement(
        const tinygltf::Model& model,
        const tinygltf::Accessor& accessor,
        size_t index)
    {
        const unsigned char* ptr =
            getAccessorElementPointer(model, accessor, index);

        return *reinterpret_cast<const T*>(ptr);
    }

    glm::mat4 getNodeTransform(const tinygltf::Node& node)
    {
        glm::mat4 transform{ 1.0f };

        if (node.matrix.size() == 16)
        {
            transform[0][0] = static_cast<float>(node.matrix[0]);
            transform[0][1] = static_cast<float>(node.matrix[1]);
            transform[0][2] = static_cast<float>(node.matrix[2]);
            transform[0][3] = static_cast<float>(node.matrix[3]);

            transform[1][0] = static_cast<float>(node.matrix[4]);
            transform[1][1] = static_cast<float>(node.matrix[5]);
            transform[1][2] = static_cast<float>(node.matrix[6]);
            transform[1][3] = static_cast<float>(node.matrix[7]);

            transform[2][0] = static_cast<float>(node.matrix[8]);
            transform[2][1] = static_cast<float>(node.matrix[9]);
            transform[2][2] = static_cast<float>(node.matrix[10]);
            transform[2][3] = static_cast<float>(node.matrix[11]);

            transform[3][0] = static_cast<float>(node.matrix[12]);
            transform[3][1] = static_cast<float>(node.matrix[13]);
            transform[3][2] = static_cast<float>(node.matrix[14]);
            transform[3][3] = static_cast<float>(node.matrix[15]);

            return transform;
        }

        if (node.translation.size() == 3)
        {
            transform = glm::translate(
                transform,
                glm::vec3(
                    static_cast<float>(node.translation[0]),
                    static_cast<float>(node.translation[1]),
                    static_cast<float>(node.translation[2])));
        }

        if (node.rotation.size() == 4)
        {
            glm::quat rotation(
                static_cast<float>(node.rotation[3]),
                static_cast<float>(node.rotation[0]),
                static_cast<float>(node.rotation[1]),
                static_cast<float>(node.rotation[2]));

            transform *= glm::mat4_cast(rotation);
        }

        if (node.scale.size() == 3)
        {
            transform = glm::scale(
                transform,
                glm::vec3(
                    static_cast<float>(node.scale[0]),
                    static_cast<float>(node.scale[1]),
                    static_cast<float>(node.scale[2])));
        }

        return transform;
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
        loaded = loader.LoadBinaryFromFile(&gltfModel, &error, &warning, gltfPath);
    }
    else
    {
        loaded = loader.LoadASCIIFromFile(&gltfModel, &error, &warning, gltfPath);
    }

    if (!loaded)
    {
        throw std::runtime_error("failed to load glTF model: " + gltfPath + " " + error);
    }

    const std::string directory = getDirectory(gltfPath);

    m_Textures.push_back(std::make_unique<Texture>(
        physicalDevice,
        logicalDevice,
        commandSystem,
        allocator,
        std::string(TEXTURE_DIR) + "/texture.jpg",
        VK_FORMAT_R8G8B8A8_SRGB));

    m_TextureRefs.push_back(m_Textures.back().get());

    for (size_t textureIndex = 0; textureIndex < gltfModel.textures.size(); textureIndex++)
    {
        const tinygltf::Texture& gltfTexture = gltfModel.textures[textureIndex];

        if (gltfTexture.source < 0)
        {
            continue;
        }

        const VkFormat textureFormat =
            getTextureFormatForGltfTexture(gltfModel, static_cast<int>(textureIndex));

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

    auto processPrimitive =
        [&](const tinygltf::Primitive& primitive, const glm::mat4& nodeTransform)
        {
            if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
            {
                return;
            }

            if (!primitive.attributes.contains("POSITION"))
            {
                return;
            }

            const tinygltf::Accessor& posAccessor =
                gltfModel.accessors[primitive.attributes.at("POSITION")];

            const tinygltf::Accessor* uvAccessor = nullptr;
            const tinygltf::Accessor* normalAccessor = nullptr;
            const tinygltf::Accessor* tangentAccessor = nullptr;

            if (primitive.attributes.contains("TEXCOORD_0"))
            {
                uvAccessor =
                    &gltfModel.accessors[primitive.attributes.at("TEXCOORD_0")];
            }

            if (primitive.attributes.contains("NORMAL"))
            {
                normalAccessor =
                    &gltfModel.accessors[primitive.attributes.at("NORMAL")];
            }

            if (primitive.attributes.contains("TANGENT"))
            {
                tangentAccessor =
                    &gltfModel.accessors[primitive.attributes.at("TANGENT")];
            }

            glm::mat3 normalMatrix =
                glm::transpose(glm::inverse(glm::mat3(nodeTransform)));

            std::vector<Vertex> vertices;
            vertices.reserve(posAccessor.count);

            for (size_t i = 0; i < posAccessor.count; i++)
            {
                Vertex v{};

                const float* position =
                    reinterpret_cast<const float*>(
                        getAccessorElementPointer(gltfModel, posAccessor, i));

                glm::vec4 transformedPosition =
                    nodeTransform * glm::vec4(position[0], position[1], position[2], 1.0f);

                glm::vec3 worldPos{ transformedPosition.x, transformedPosition.y, transformedPosition.z };

                m_MinBounds = glm::min(m_MinBounds, worldPos);
                m_MaxBounds = glm::max(m_MaxBounds, worldPos);

                v.pos[0] = transformedPosition.x;
                v.pos[1] = transformedPosition.y;
                v.pos[2] = transformedPosition.z;

                v.color[0] = 1.0f;
                v.color[1] = 1.0f;
                v.color[2] = 1.0f;

                if (uvAccessor)
                {
                    const float* uv =
                        reinterpret_cast<const float*>(
                            getAccessorElementPointer(gltfModel, *uvAccessor, i));

                    v.uv[0] = uv[0];
                    v.uv[1] = uv[1];
                }
                else
                {
                    v.uv[0] = 0.0f;
                    v.uv[1] = 0.0f;
                }

                if (normalAccessor)
                {
                    const float* normal =
                        reinterpret_cast<const float*>(
                            getAccessorElementPointer(gltfModel, *normalAccessor, i));

                    glm::vec3 transformedNormal =
                        glm::normalize(normalMatrix * glm::vec3(normal[0], normal[1], normal[2]));

                    v.normal[0] = transformedNormal.x;
                    v.normal[1] = transformedNormal.y;
                    v.normal[2] = transformedNormal.z;
                }
                else
                {
                    v.normal[0] = 0.0f;
                    v.normal[1] = 0.0f;
                    v.normal[2] = 1.0f;
                }

                if (tangentAccessor)
                {
                    const float* tangent =
                        reinterpret_cast<const float*>(
                            getAccessorElementPointer(gltfModel, *tangentAccessor, i));

                    glm::vec3 transformedTangent =
                        glm::normalize(normalMatrix * glm::vec3(tangent[0], tangent[1], tangent[2]));

                    v.tangent[0] = transformedTangent.x;
                    v.tangent[1] = transformedTangent.y;
                    v.tangent[2] = transformedTangent.z;
                    v.tangent[3] = tangent[3];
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

                indices.reserve(indexAccessor.count);

                for (size_t i = 0; i < indexAccessor.count; i++)
                {
                    switch (indexAccessor.componentType)
                    {
                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                        indices.push_back(
                            static_cast<uint32_t>(
                                readScalarAccessorElement<uint16_t>(gltfModel, indexAccessor, i)));
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                        indices.push_back(
                            readScalarAccessorElement<uint32_t>(gltfModel, indexAccessor, i));
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                        indices.push_back(
                            static_cast<uint32_t>(
                                readScalarAccessorElement<uint8_t>(gltfModel, indexAccessor, i)));
                        break;

                    default:
                        throw std::runtime_error("unsupported glTF index component type");
                    }
                }
            }
            else
            {
                for (uint32_t i = 0; i < static_cast<uint32_t>(vertices.size()); i++)
                {
                    indices.push_back(i);
                }
            }

            Primitive out{};

            out.mesh = Mesh(allocator, vertices, indices);

            out.albedoTextureIndex =
                getBaseColorTextureIndex(gltfModel, primitive.material);

            out.metallicRoughnessTextureIndex =
                getMetallicRoughnessTextureIndex(gltfModel, primitive.material);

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
                getNormalTextureIndex(gltfModel, primitive.material);

            out.hasNormalTexture =
                out.normalTextureIndex >= 0;

            if (primitive.material >= 0)
            {
                const tinygltf::Material& material =
                    gltfModel.materials[primitive.material];

                out.alphaMasked =
                    material.alphaMode == "MASK";

                out.alphaCutoff =
                    static_cast<float>(material.alphaCutoff);
            }

            m_Primitives.push_back(std::move(out));
        };

    std::function<void(int, const glm::mat4&)> processNode =
        [&](int nodeIndex, const glm::mat4& parentTransform)
        {
            const tinygltf::Node& node =
                gltfModel.nodes[nodeIndex];

            glm::mat4 nodeTransform =
                parentTransform * getNodeTransform(node);

            if (node.mesh >= 0)
            {
                const tinygltf::Mesh& mesh =
                    gltfModel.meshes[node.mesh];

                for (const tinygltf::Primitive& primitive : mesh.primitives)
                {
                    processPrimitive(primitive, nodeTransform);
                }
            }

            for (int childIndex : node.children)
            {
                processNode(childIndex, nodeTransform);
            }
        };

    int sceneIndex = gltfModel.defaultScene;

    if (sceneIndex < 0)
    {
        sceneIndex = 0;
    }

    if (sceneIndex >= static_cast<int>(gltfModel.scenes.size()))
    {
        throw std::runtime_error("glTF model has no valid scene");
    }

    const tinygltf::Scene& scene =
        gltfModel.scenes[sceneIndex];

    for (int nodeIndex : scene.nodes)
    {
        processNode(nodeIndex, glm::mat4(1.0f));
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

    if (material.pbrMetallicRoughness.metallicRoughnessTexture.index < 0)
    {
        return -1;
    }

    return material.pbrMetallicRoughness.metallicRoughnessTexture.index + 1;
}

int Model::getNormalTextureIndex(
    const tinygltf::Model& gltfModel,
    int materialIndex) const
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

void Model::draw(
    VkCommandBuffer commandBuffer,
    VkPipelineLayout pipelineLayout) const
{
    for (const Primitive& primitive : m_Primitives)
    {
        PushConstantData push{};

        push.scale = 1.0f;

        push.albedoTextureIndex =
            primitive.albedoTextureIndex;

        push.metallicRoughnessTextureIndex =
            primitive.metallicRoughnessTextureIndex;

        push.normalTextureIndex =
            primitive.normalTextureIndex;

        push.metallicFactor =
            primitive.metallicFactor;

        push.roughnessFactor =
            primitive.roughnessFactor;

        push.hasMetallicRoughnessTexture =
            primitive.hasMetallicRoughnessTexture ? 1 : 0;
        push.alphaMasked =
            primitive.alphaMasked ? 1 : 0;

        push.alphaCutoff =
            primitive.alphaCutoff;
        push.hasNormalTexture =
            primitive.hasNormalTexture ? 1 : 0;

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

void Model::drawShadow(VkCommandBuffer commandBuffer, VkPipelineLayout pipelineLayout,const glm::mat4& lightViewProj) const
{
    for (const Primitive& primitive : m_Primitives)
    {
        ShadowPushConstants push{};

        push.lightViewProj = lightViewProj;
        push.model = m_ModelMatrix;
        push.albedoTextureIndex = primitive.albedoTextureIndex;
        push.alphaMasked = primitive.alphaMasked ? 1 : 0;
        push.alphaCutoff = primitive.alphaCutoff;

        vkCmdPushConstants(
            commandBuffer,
            pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(ShadowPushConstants),
            &push);

        primitive.mesh.bind(commandBuffer);
        primitive.mesh.draw(commandBuffer);
    }
}