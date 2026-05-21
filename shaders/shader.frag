#version 450

layout(binding = 1) uniform sampler2D textures[128];

layout(push_constant) uniform PushConstantData
{
    float scale;

    int albedoTextureIndex;
    int metallicRoughnessTextureIndex;

    float metallicFactor;
    float roughnessFactor;

    int hasMetallicRoughnessTexture;
} push;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) in vec3 fragWorldNormal;
layout(location = 3) flat in int fragAlbedoTextureIndex;
layout(location = 4) flat in int fragMetallicRoughnessTextureIndex;
layout(location = 5) in vec3 fragWorldPosition;

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;
layout(location = 3) out vec4 outPosition;

void main()
{
    vec4 sampledAlbedo =
        texture(textures[fragAlbedoTextureIndex], fragTexCoord);

    if (sampledAlbedo.a < 0.1)
    {
        discard;
    }

    vec3 albedo =
        sampledAlbedo.rgb * fragColor;

    vec3 encodedNormal =
        normalize(fragWorldNormal) * 0.5 + 0.5;

    float metallic =
        push.metallicFactor;

    float roughness =
        push.roughnessFactor;

    if (push.hasMetallicRoughnessTexture == 1)
    {
        vec4 metallicRoughness =
            texture(
                textures[fragMetallicRoughnessTextureIndex],
                fragTexCoord);

        roughness = metallicRoughness.g;
        metallic = metallicRoughness.b;
    }

    roughness = clamp(roughness, 0.04, 1.0);
    metallic = clamp(metallic, 0.0, 1.0);

    outAlbedo = vec4(albedo, 1.0);
    outNormal = vec4(encodedNormal, 1.0);
    outMaterial = vec4(metallic, roughness, 0.0, 1.0);
    outPosition = vec4(fragWorldPosition, 1.0);
}