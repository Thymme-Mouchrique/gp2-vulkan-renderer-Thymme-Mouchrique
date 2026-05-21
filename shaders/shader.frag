#version 450

layout(binding = 1) uniform sampler2D textures[128];

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) in vec3 fragWorldNormal;
layout(location = 3) flat in int fragTextureIndex;

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;

void main()
{
    vec4 sampledColor =
        texture(textures[fragTextureIndex], fragTexCoord);

    if (sampledColor.a < 0.1)
    {
        discard;
    }

    vec3 albedo =
        sampledColor.rgb * fragColor;

    vec3 encodedNormal =
        normalize(fragWorldNormal) * 0.5 + 0.5;

    float roughness = 0.5;
    float metallic = 0.0;

    outAlbedo = vec4(albedo, 1.0);

    outNormal = vec4(encodedNormal, 1.0);

    outMaterial = vec4(
        roughness,
        metallic,
        0.0,
        1.0);
}