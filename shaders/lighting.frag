#version 450

layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D gMaterial;
layout(binding = 3) uniform sampler2D gPosition;

layout(binding = 5) uniform LightingCameraData
{
    vec4 cameraPosition;
    mat4 inverseViewProjection;
} cameraData;

layout(set = 0, binding = 6)
uniform samplerCube environmentMap;

layout(set = 0, binding = 7)
uniform samplerCube irradianceMap;

struct PointLight
{
    vec4 position;
    vec4 color;
};

struct DirectionalLight
{
    vec4 direction;
    vec4 color;
};

layout(std430, binding = 4) readonly buffer LightBuffer
{
    PointLight lights[4];
    DirectionalLight directionalLight;

    int lightCount;
    int useDirectionalLight;
} lightBuffer;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

float DistributionGGX(vec3 normal, vec3 halfway, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;

    float nDotH = max(dot(normal, halfway), 0.0);
    float nDotH2 = nDotH * nDotH;

    float denominator = nDotH2 * (a2 - 1.0) + 1.0;
    denominator = PI * denominator * denominator;

    return a2 / max(denominator, 0.0001);
}

float GeometrySchlickGGX(float nDotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    float denominator = nDotV * (1.0 - k) + k;

    return nDotV / max(denominator, 0.0001);
}

float GeometrySmith(
    vec3 normal,
    vec3 viewDirection,
    vec3 lightDirection,
    float roughness)
{
    float nDotV = max(dot(normal, viewDirection), 0.0);
    float nDotL = max(dot(normal, lightDirection), 0.0);

    float ggxView = GeometrySchlickGGX(nDotV, roughness);
    float ggxLight = GeometrySchlickGGX(nDotL, roughness);

    return ggxView * ggxLight;
}

vec3 FresnelSchlick(float cosTheta, vec3 f0)
{
    return f0 + (1.0 - f0) *
        pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 CalculateBRDF(
    vec3 albedo,
    vec3 normal,
    vec3 viewDirection,
    vec3 lightDirection,
    vec3 radiance,
    float metallic,
    float roughness)
{
    vec3 halfway = normalize(viewDirection + lightDirection);

    vec3 f0 = vec3(0.04);
    f0 = mix(f0, albedo, metallic);

    float ndf = DistributionGGX(normal, halfway, roughness);
    float geometry =
        GeometrySmith(normal, viewDirection, lightDirection, roughness);

    vec3 fresnel =
        FresnelSchlick(max(dot(halfway, viewDirection), 0.0), f0);

    vec3 numerator = ndf * geometry * fresnel;

    float denominator =
        4.0 *
        max(dot(normal, viewDirection), 0.0) *
        max(dot(normal, lightDirection), 0.0);

    vec3 specular = numerator / max(denominator, 0.0001);

    vec3 kS = fresnel;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    float nDotL = max(dot(normal, lightDirection), 0.0);

    return (kD * albedo / PI + specular) * radiance * nDotL;
}

void main()
{
    ivec2 pixelCoord = ivec2(gl_FragCoord.xy);

    vec3 albedo =
        texelFetch(gAlbedo, pixelCoord, 0).rgb;

    vec3 normal =
        texelFetch(gNormal, pixelCoord, 0).rgb;

    vec4 material =
        texelFetch(gMaterial, pixelCoord, 0);

    vec3 worldPosition =
        texelFetch(gPosition, pixelCoord, 0).xyz;

    bool hasGeometry =
        length(normal) > 0.001;

    if (!hasGeometry)
    {
        vec2 resolution =
            vec2(textureSize(gPosition, 0));

        vec2 uv =
            (gl_FragCoord.xy / resolution) * 2.0 - 1.0;

        vec4 clip =
            vec4(uv.x, uv.y, 1.0, 1.0);

        vec4 world =
            cameraData.inverseViewProjection * clip;

        world /= world.w;

        vec3 skyDirection =
            normalize(world.xyz - cameraData.cameraPosition.xyz);

        skyDirection.y *= -1.0;
        skyDirection.x *= -1.0;

        vec3 skyColor =
            texture(environmentMap, skyDirection).rgb;

        outColor = vec4(skyColor, 1.0);
        return;
    }

    normal = normalize(normal * 2.0 - 1.0);

    float metallic = material.r;
    float roughness = material.g;

    vec3 viewDirection =
        normalize(cameraData.cameraPosition.xyz - worldPosition);

    vec3 finalLighting = vec3(0.0);

    if (lightBuffer.useDirectionalLight == 1)
    {
        vec3 lightDirection =
            normalize(-lightBuffer.directionalLight.direction.xyz);

        vec3 radiance =
            lightBuffer.directionalLight.color.rgb;

        finalLighting += CalculateBRDF(
            albedo,
            normal,
            viewDirection,
            lightDirection,
            radiance,
            metallic,
            roughness);
    }

    int count = min(lightBuffer.lightCount, 4);

    for (int i = 0; i < count; i++)
    {
        vec3 lightPosition =
            lightBuffer.lights[i].position.xyz;

        vec3 lightColor =
            lightBuffer.lights[i].color.rgb;

        vec3 lightDirection =
            normalize(lightPosition - worldPosition);

        float distance =
            length(lightPosition - worldPosition);

        float attenuation =
            1.0 / max(distance * distance, 0.01);

        vec3 radiance =
            lightColor * attenuation;

        finalLighting += CalculateBRDF(
            albedo,
            normal,
            viewDirection,
            lightDirection,
            radiance,
            metallic,
            roughness);
    }

    vec3 irradianceDirection = normal;
    irradianceDirection.y *= -1.0;

    vec3 ambient = texture(irradianceMap, irradianceDirection).rgb * albedo;

    outColor = vec4(ambient + finalLighting, 1.0);
}