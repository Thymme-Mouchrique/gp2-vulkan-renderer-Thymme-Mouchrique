#version 450

layout(location = 0) in vec2 fragUV;

layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D gMaterial;

layout(location = 0) out vec4 outColor;

void main()
{
    vec3 albedo = texture(gAlbedo, fragUV).rgb;

    vec3 normal = texture(gNormal, fragUV).xyz;
    normal = normalize(normal * 2.0 - 1.0);

    vec3 lightDirection = normalize(vec3(-1.0, -1.0, -0.5));

    float NdotL = max(dot(normal, -lightDirection), 0.0);

    vec3 ambient = albedo * 0.05;
    vec3 diffuse = albedo * NdotL * 4.0;

    vec3 lighting = ambient + diffuse;  

    outColor = vec4(lighting, 1.0);
}