#version 450

layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D gMaterial;
layout(binding = 3) uniform sampler2D gPosition;

struct PointLight
{
    vec3 position;
    float intensityCandela;

    vec3 color;
    float radiusMeters;
};

struct DirectionalLight
{
    vec3 direction;
    float illuminanceLux;

    vec3 color;
    float padding;
};

layout(std430, binding = 4) readonly buffer LightBuffer
{
    PointLight lights[4];
    DirectionalLight directionalLight;

    int lightCount;
    int useDirectionalLight;
} lightBuffer;

layout(binding = 5) uniform LightingCameraData
{
    vec4 cameraPosition;
    mat4 inverseViewProjection;
} cameraData;

layout(binding = 6) uniform samplerCube environmentMap;
layout(binding = 7) uniform samplerCube irradianceMap;
layout(binding = 8) uniform sampler2DShadow shadowMap;

layout(binding = 9) uniform ShadowData
{
    mat4 lightViewProj;
} shadowData;

layout(push_constant) uniform LightingPushConstants
{
    float iblFactor;
    int debugMode;
    int padding0;
    int padding1;
} push;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

vec3 TransformEnvironmentSampleDirection(vec3 direction)
{
    return vec3(-direction.x, -direction.y, direction.z);
}

vec3 TransformIrradianceSampleDirection(vec3 direction)
{
    return vec3(direction.x, -direction.y, direction.z);
}

vec3 WorldToShadowCoords(vec3 worldPosition)
{
    vec4 lightSpace = shadowData.lightViewProj * vec4(worldPosition, 1.0);
    vec3 projCoords = lightSpace.xyz / lightSpace.w;
    projCoords.xy = projCoords.xy * 0.5 + 0.5;
    return projCoords;
}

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

float GeometrySmith(vec3 normal, vec3 viewDirection, vec3 lightDirection, float roughness)
{
    float nDotV = max(dot(normal, viewDirection), 0.0);
    float nDotL = max(dot(normal, lightDirection), 0.0);

    float ggxView = GeometrySchlickGGX(nDotV, roughness);
    float ggxLight = GeometrySchlickGGX(nDotL, roughness);

    return ggxView * ggxLight;
}

vec3 FresnelSchlick(float cosTheta, vec3 f0)
{
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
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
    roughness = clamp(roughness, 0.04, 1.0);
    metallic = clamp(metallic, 0.0, 1.0);

    vec3 halfway = normalize(viewDirection + lightDirection);

    vec3 f0 = vec3(0.04);
    f0 = mix(f0, albedo, metallic);

    float ndf = DistributionGGX(normal, halfway, roughness);
    float geometry = GeometrySmith(normal, viewDirection, lightDirection, roughness);
    vec3 fresnel = FresnelSchlick(max(dot(halfway, viewDirection), 0.0), f0);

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

float CalculateShadow(vec3 worldPosition, vec3 normal, vec3 lightDirection)
{
    float nDotL = dot(normal, lightDirection);

    if (nDotL <= 0.02)
    {
        return 0.0;
    }

    vec3 coords = WorldToShadowCoords(worldPosition);

    if (
        coords.x < 0.0 || coords.x > 1.0 ||
        coords.y < 0.0 || coords.y > 1.0 ||
        coords.z < 0.0 || coords.z > 1.0)
    {
        return 1.0;
    }

    float bias = 0.0003;
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));

    float visibility = 0.0;
    float samples = 0.0;

    for (int x = -2; x <= 2; ++x)
    {
        for (int y = -2; y <= 2; ++y)
        {
            vec2 offset = vec2(x, y) * texelSize;
            visibility += texture(shadowMap, vec3(coords.xy + offset, coords.z - bias));
            samples += 1.0;
        }
    }

    return visibility / samples;
}

vec3 SampleSky(ivec2 pixelCoord)
{
    vec2 uv = (vec2(pixelCoord) + vec2(0.5)) / vec2(textureSize(gPosition, 0));
    vec2 ndc = uv * 2.0 - 1.0;

    vec4 clip = vec4(ndc, 1.0, 1.0);
    vec4 world = cameraData.inverseViewProjection * clip;
    world /= world.w;

    vec3 skyDirection = normalize(world.xyz - cameraData.cameraPosition.xyz);
    return texture(environmentMap, TransformEnvironmentSampleDirection(skyDirection)).rgb;
}

void main()
{
    ivec2 pixelCoord = ivec2(gl_FragCoord.xy);

    vec4 albedoSample = texelFetch(gAlbedo, pixelCoord, 0);
    vec3 albedo = albedoSample.rgb;

    vec3 encodedNormal = texelFetch(gNormal, pixelCoord, 0).rgb;
    vec4 material = texelFetch(gMaterial, pixelCoord, 0);

    vec4 positionSample = texelFetch(gPosition, pixelCoord, 0);
    vec3 worldPosition = positionSample.xyz;

    bool hasGeometry = positionSample.a > 0.5;

    if (!hasGeometry)
    {
        outColor = vec4(SampleSky(pixelCoord), 1.0);
        return;
    }

    vec3 normal = normalize(encodedNormal * 2.0 - 1.0);

    float metallic = clamp(material.r, 0.0, 1.0);
    float roughness = clamp(material.g, 0.04, 1.0);

    if (push.debugMode == 1)
    {
        vec3 positionDebug = fract(abs(worldPosition) * 0.1);
        outColor = vec4(positionDebug, 1.0);
        return;
    }

    if (push.debugMode == 2)
    {
        outColor = vec4(encodedNormal, 1.0);
        return;
    }

    if (push.debugMode == 3)
    {
        outColor = vec4(albedo, 1.0);
        return;
    }

    if (push.debugMode == 4)
    {
        outColor = vec4(material.rgb, 1.0);
        return;
    }

    if (push.debugMode == 5)
    {
        outColor = vec4(vec3(material.r), 1.0);
        return;
    }

    if (push.debugMode == 6)
    {
        outColor = vec4(vec3(material.g), 1.0);
        return;
    }

    if (push.debugMode == 7)
    {
        outColor = vec4(vec3(albedoSample.a), 1.0);
        return;
    }

    if (push.debugMode == 8)
    {
        if (lightBuffer.useDirectionalLight == 0)
        {
            outColor = vec4(1.0, 0.0, 1.0, 1.0);
            return;
        }

        vec3 lightDirection = normalize(-lightBuffer.directionalLight.direction);
        vec3 coords = WorldToShadowCoords(worldPosition);

        if (
            coords.x < 0.0 || coords.x > 1.0 ||
            coords.y < 0.0 || coords.y > 1.0 ||
            coords.z < 0.0 || coords.z > 1.0)
        {
            outColor = vec4(1.0, 0.0, 1.0, 1.0);
            return;
        }

        float shadow = CalculateShadow(worldPosition, normal, lightDirection);
        outColor = vec4(vec3(shadow), 1.0);
        return;
    }

    if (push.debugMode == 9)
    {
        vec3 irradianceDirection = TransformIrradianceSampleDirection(normal);
        vec3 diffuseIrradiance = texture(irradianceMap, irradianceDirection).rgb;
        outColor = vec4(diffuseIrradiance, 1.0);
        return;
    }

    vec3 viewDirection = normalize(cameraData.cameraPosition.xyz - worldPosition);
    vec3 finalLighting = vec3(0.0);

    if (lightBuffer.useDirectionalLight == 1)
    {
        vec3 lightDirection = normalize(-lightBuffer.directionalLight.direction);

        vec3 radiance =
            lightBuffer.directionalLight.color *
            max(lightBuffer.directionalLight.illuminanceLux, 0.0);

        vec3 directionalLighting = CalculateBRDF(
            albedo,
            normal,
            viewDirection,
            lightDirection,
            radiance,
            metallic,
            roughness);

        float shadow = CalculateShadow(worldPosition, normal, lightDirection);
        finalLighting += directionalLighting * shadow;
    }

    int count = min(lightBuffer.lightCount, 4);

    for (int i = 0; i < count; ++i)
    {
        vec3 toLight = lightBuffer.lights[i].position - worldPosition;

        float distanceSq = max(dot(toLight, toLight), 0.0001);
        float distance = sqrt(distanceSq);
        vec3 lightDirection = toLight / distance;

        vec3 radiance =
            lightBuffer.lights[i].color *
            max(lightBuffer.lights[i].intensityCandela, 0.0) /
            distanceSq;

        float radius = lightBuffer.lights[i].radiusMeters;

        if (radius > 0.0)
        {
            float rangeAttenuation = 1.0 - smoothstep(radius * 0.8, radius, distance);
            radiance *= rangeAttenuation;
        }

        finalLighting += CalculateBRDF(
            albedo,
            normal,
            viewDirection,
            lightDirection,
            radiance,
            metallic,
            roughness);
    }

    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    float nDotV = max(dot(normal, viewDirection), 0.0);
    vec3 fresnel = FresnelSchlick(nDotV, f0);

    vec3 kS = fresnel;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    vec3 irradianceDirection = TransformIrradianceSampleDirection(normal);
    vec3 diffuseIrradiance = texture(irradianceMap, irradianceDirection).rgb;
    vec3 ambient = kD * diffuseIrradiance * albedo * push.iblFactor;

    outColor = vec4(ambient + finalLighting, 1.0);
}