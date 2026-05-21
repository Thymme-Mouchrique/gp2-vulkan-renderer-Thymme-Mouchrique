#version 450

layout(binding = 0) uniform UniformBufferObject
{
    mat4 model;
    mat4 view;
    mat4 proj;
} ubo;

layout(push_constant) uniform PushConstantData
{
    float scale;
    int albedoTextureIndex;
    int metallicRoughnessTextureIndex;
} pushData;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec3 inNormal;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragTexCoord;
layout(location = 2) out vec3 fragWorldNormal;
layout(location = 3) flat out int fragAlbedoTextureIndex;
layout(location = 4) flat out int fragMetallicRoughnessTextureIndex;
layout(location = 5) out vec3 fragWorldPosition;

void main()
{
    vec4 worldPosition =
        ubo.model * vec4(inPosition * pushData.scale, 1.0);

    gl_Position =
        ubo.proj * ubo.view * worldPosition;

    fragColor = inColor;
    fragTexCoord = inTexCoord;

    mat3 normalMatrix =
        transpose(inverse(mat3(ubo.model)));

    fragWorldNormal =
        normalize(normalMatrix * inNormal);

    fragAlbedoTextureIndex =
        pushData.albedoTextureIndex;

    fragMetallicRoughnessTextureIndex =
        pushData.metallicRoughnessTextureIndex;

    fragWorldPosition =
        worldPosition.xyz;
}