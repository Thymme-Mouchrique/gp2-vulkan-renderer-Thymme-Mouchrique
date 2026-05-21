#version 450

layout(location = 0) in vec2 fragUV;

layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D gMaterial;

layout(location = 0) out vec4 outColor;

void main()
{
    vec3 albedo =
        texture(gAlbedo, fragUV).rgb;

    vec3 normal =
        texture(gNormal, fragUV).rgb;

    normal = normalize(normal * 2.0 - 1.0);

    float roughness =
        texture(gMaterial, fragUV).r;

    vec3 lightDir =
        normalize(vec3(-0.5, -1.0, -0.3));

    float NdotL =
        max(dot(normal, -lightDir), 0.0);

    vec3 ambient =
        albedo * 0.1;

    vec3 diffuse =
        albedo * NdotL;

    vec3 finalColor =
        ambient + diffuse;

    outColor = vec4(finalColor, 1.0);
}