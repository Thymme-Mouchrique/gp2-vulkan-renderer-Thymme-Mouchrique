#include "Model.h"

#include <filesystem>
#include <stdexcept>
#include <unordered_map>

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace
{
    struct PushConstantData
    {
        float scale = 1.0f;
        int textureIndex = 0;
    };

    template <typename T>
    const T* accessorData(const tinygltf::Model& model, const tinygltf::Accessor& accessor)
    {
        const tinygltf::BufferView& view = model.bufferViews[accessor.bufferView];
        const tinygltf::Buffer& buffer = model.buffers[view.buffer];

        const size_t offset = view.byteOffset + accessor.byteOffset;
        return reinterpret_cast<const T*>(buffer.data.data() + offset);
    }

    std::string parentDirectory(const std::string& path)
    {
        std::filesystem::path filePath(path);
        return filePath.parent_path().string();
    }

    std::string makePath(const std::string& directory, const std::string& file)
    {
        return (std::filesystem::path(directory) / file).string();
    }
}

Model::Model(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkCommandPool commandPool,
    const std::string& gltfPath)
{
    loadFromGltf(physicalDevice, logicalDevice, commandPool, gltfPath);
}

void Model::loadFromGltf(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkCommandPool commandPool,
    const std::string& gltfPath)
{
    tinygltf::TinyGLTF loader;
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

    if (!warning.empty())
    {
    }

    if (!loaded)
    {
        throw std::runtime_error("failed to load glTF model: " + gltfPath + " " + error);
    }

    const std::string directory = parentDirectory(gltfPath);

    loadTextures(physicalDevice, logicalDevice, commandPool, directory);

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

            const tinygltf::Accessor& positionAccessor =
                gltfModel.accessors[primitive.attributes.at("POSITION")];

            const float* positions = accessorData<float>(gltfModel, positionAccessor);

            const float* texcoords = nullptr;
            bool hasTexcoords = primitive.attributes.contains("TEXCOORD_0");

            if (hasTexcoords)
            {
                const tinygltf::Accessor& texcoordAccessor =
                    gltfModel.accessors[primitive.attributes.at("TEXCOORD_0")];

                texcoords = accessorData<float>(gltfModel, texcoordAccessor);
            }

            std::vector<Vertex> vertices;
            vertices.reserve(positionAccessor.count);

            for (size_t i = 0; i < positionAccessor.count; i++)
            {
                Vertex vertex{};

                vertex.pos[0] = positions[i * 3 + 0];
                vertex.pos[1] = positions[i * 3 + 1];
                vertex.pos[2] = positions[i * 3 + 2];

                vertex.color[0] = 1.0f;
                vertex.color[1] = 1.0f;
                vertex.color[2] = 1.0f;

                if (hasTexcoords)
                {
                    vertex.uv[0] = texcoords[i * 2 + 0];
                    vertex.uv[1] = texcoords[i * 2 + 1];
                }
                else
                {
                    vertex.uv[0] = 0.0f;
                    vertex.uv[1] = 0.0f;
                }

                vertices.push_back(vertex);
            }

            std::vector<uint32_t> indices;

            if (primitive.indices >= 0)
            {
                const tinygltf::Accessor& indexAccessor =
                    gltfModel.accessors[primitive.indices];

                const tinygltf::BufferView& indexView =
                    gltfModel.bufferViews[indexAccessor.bufferView];

                const tinygltf::Buffer& indexBuffer =
                    gltfModel.buffers[indexView.buffer];

                const unsigned char* indexData =
                    indexBuffer.data.data() + indexView.byteOffset + indexAccessor.byteOffset;

                indices.reserve(indexAccessor.count);

                for (size_t i = 0; i < indexAccessor.count; i++)
                {
                    switch (indexAccessor.componentType)
                    {
                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                        indices.push_back(reinterpret_cast<const uint16_t*>(indexData)[i]);
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                        indices.push_back(reinterpret_cast<const uint32_t*>(indexData)[i]);
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                        indices.push_back(reinterpret_cast<const uint8_t*>(indexData)[i]);
                        break;

                    default:
                        throw std::runtime_error("unsupported glTF index type");
                    }
                }
            }
            else
            {
                indices.reserve(vertices.size());

                for (uint32_t i = 0; i < static_cast<uint32_t>(vertices.size()); i++)
                {
                    indices.push_back(i);
                }
            }

            Primitive outPrimitive{};
            outPrimitive.mesh = Mesh(
                physicalDevice,
                logicalDevice,
                vertices,
                indices);

            outPrimitive.textureIndex = getBaseColorTextureIndex(primitive.material);

            m_Primitives.push_back(std::move(outPrimitive));
        }
    }

    if (m_Primitives.empty())
    {
        throw std::runtime_error("glTF model loaded, but no renderable primitives were found");
    }
}

void Model::loadTextures(
    PhysicalDevice& physicalDevice,
    LogicalDevice& logicalDevice,
    VkCommandPool commandPool,
    const std::string& directory)
{
    // Texture 0 is expected to be your fallback texture.
    // Renderer should add its fallback texture ref before model texture refs if needed.
    // For now this loader fills actual glTF textures starting at index 0.

    tinygltf::TinyGLTF loader;
    tinygltf::Model gltfModel;
    std::string error;
    std::string warning;

    // This is intentionally empty. Textures are loaded during loadFromGltf where the model exists.
    // Kept as a function so the class structure is ready for texture loading in the next patch.
}

int Model::getBaseColorTextureIndex(int materialIndex) const
{
    // Temporary until texture extraction is wired.
    // Keeps geometry loading working first.
    return 0;
}

void Model::draw(VkCommandBuffer commandBuffer, VkPipelineLayout pipelineLayout) const
{
    for (const Primitive& primitive : m_Primitives)
    {
        PushConstantData pushData{};
        pushData.scale = 1.0f;
        pushData.textureIndex = primitive.textureIndex;

        vkCmdPushConstants(
            commandBuffer,
            pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(PushConstantData),
            &pushData);

        primitive.mesh.bind(commandBuffer);
        primitive.mesh.draw(commandBuffer);
    }
}
