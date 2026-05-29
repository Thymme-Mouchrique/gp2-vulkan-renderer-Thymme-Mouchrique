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
    int normalTextureIndex;

    float metallicFactor;
    float roughnessFactor;

    int hasMetallicRoughnessTexture;
    int hasNormalTexture;

    int alphaMasked;
    float alphaCutoff;
} push;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec3 inNormal;
layout(location = 4) in vec4 inTangent;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragTexCoord;
layout(location = 2) out vec3 fragWorldNormal;
layout(location = 3) flat out int fragAlbedoTextureIndex;
layout(location = 4) flat out int fragMetallicRoughnessTextureIndex;
layout(location = 5) out vec3 fragWorldPosition;
layout(location = 6) out vec3 fragWorldTangent;
layout(location = 7) out float fragTangentSign;
layout(location = 8) flat out int fragNormalTextureIndex;
layout(location = 9) flat out int fragHasNormalTexture;

void main()
{
    vec3 scaledPosition = inPosition * push.scale;

    vec4 worldPosition =
        ubo.model * vec4(scaledPosition, 1.0);

    mat3 normalMatrix =
        transpose(inverse(mat3(ubo.model)));

    fragColor = inColor;
    fragTexCoord = inTexCoord;
    fragWorldNormal = normalize(normalMatrix * inNormal);
    fragWorldTangent = normalize(normalMatrix * inTangent.xyz);
    fragTangentSign = inTangent.w;
    fragWorldPosition = worldPosition.xyz;

    fragAlbedoTextureIndex = push.albedoTextureIndex;
    fragMetallicRoughnessTextureIndex = push.metallicRoughnessTextureIndex;
    fragNormalTextureIndex = push.normalTextureIndex;
    fragHasNormalTexture = push.hasNormalTexture;

    gl_Position = ubo.proj * ubo.view * worldPosition;
}