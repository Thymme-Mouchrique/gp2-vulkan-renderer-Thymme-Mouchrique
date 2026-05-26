#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inUV;

layout(location = 0) out vec2 fragUV;
layout(location = 1) out vec3 fragWorldPos;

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
    int normalTextureIndex;

    float metallicFactor;
    float roughnessFactor;

    int hasMetallicRoughnessTexture;
    int hasNormalTexture;
} push;

void main()
{
    vec3 scaledPosition = inPosition * push.scale;
    vec4 worldPosition = ubo.model * vec4(scaledPosition, 1.0);

    gl_Position = ubo.proj * ubo.view * worldPosition;

    fragUV = inUV;
    fragWorldPos = worldPosition.xyz;
}
