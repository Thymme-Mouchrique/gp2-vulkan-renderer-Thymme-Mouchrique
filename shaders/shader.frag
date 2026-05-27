#version 450

layout(binding = 1) uniform sampler2D textures[128];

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

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) in vec3 fragWorldNormal;
layout(location = 3) flat in int fragAlbedoTextureIndex;
layout(location = 4) flat in int fragMetallicRoughnessTextureIndex;
layout(location = 5) in vec3 fragWorldPosition;
layout(location = 6) in vec3 fragWorldTangent;
layout(location = 7) in float fragTangentSign;
layout(location = 8) flat in int fragNormalTextureIndex;
layout(location = 9) flat in int fragHasNormalTexture;

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;
layout(location = 3) out vec4 outPosition;

void main()
{
    vec4 sampledAlbedo = texture(textures[fragAlbedoTextureIndex], fragTexCoord);
    
    if (push.alphaMasked == 1 && sampledAlbedo.a < push.alphaCutoff)
    {
        discard;
    }

    vec3 albedo = sampledAlbedo.rgb * fragColor;

    vec3 worldNormal = normalize(fragWorldNormal);

    if (fragHasNormalTexture == 1)
    {
        vec3 tangent = normalize(fragWorldTangent);
        vec3 bitangent = normalize(cross(worldNormal, tangent) * fragTangentSign);

        mat3 tbn = mat3(tangent, bitangent, worldNormal);

        vec3 tangentNormal = texture(textures[fragNormalTextureIndex], fragTexCoord).xyz;
        tangentNormal = tangentNormal * 2.0 - 1.0;

        worldNormal = normalize(tbn * tangentNormal);
    }

    float metallic = push.metallicFactor;
    float roughness = push.roughnessFactor;

    if (push.hasMetallicRoughnessTexture == 1)
    {
        vec4 metallicRoughness =
            texture(textures[fragMetallicRoughnessTextureIndex], fragTexCoord);

        roughness *= metallicRoughness.g;
        metallic *= metallicRoughness.b;
    }

    roughness = clamp(roughness, 0.04, 1.0);
    metallic = clamp(metallic, 0.0, 1.0);

    vec3 encodedNormal = worldNormal * 0.5 + 0.5;

    outAlbedo = vec4(albedo, sampledAlbedo.a);
    outNormal = vec4(encodedNormal, 1.0);
    outMaterial = vec4(metallic, roughness, 0.0, 1.0);
    outPosition = vec4(fragWorldPosition, 1.0);
}