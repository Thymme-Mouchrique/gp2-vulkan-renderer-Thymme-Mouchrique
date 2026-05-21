#version 450

layout(location = 0) in vec2 fragUV;

layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D gNormal;
layout(binding = 2) uniform sampler2D gMaterial;
layout(binding = 3) uniform sampler2D gPosition;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

// fresnel approximation thing
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// ggx normal distribution function
float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;

    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float numerator = a2;

    float denominator = (NdotH2 * (a2 - 1.0) + 1.0);
    denominator = PI * denominator * denominator;

    return numerator / max(denominator, 0.0001);
}

// geometry shadowing function
float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    float numerator = NdotV;
    float denominator = NdotV * (1.0 - k) + k;

    return numerator / denominator;
}

// combines geometry terms
float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);

    float ggx1 = geometrySchlickGGX(NdotV, roughness);
    float ggx2 = geometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

void main()
{
    // get stuff from gbuffer
    vec3 albedo = texture(gAlbedo, fragUV).rgb;

    vec3 normal = texture(gNormal, fragUV).rgb;
    normal = normalize(normal * 2.0 - 1.0);

    vec3 worldPosition = texture(gPosition, fragUV).rgb;

    vec2 material = texture(gMaterial, fragUV).rg;

    float metallic = material.r;
    float roughness = material.g;

    // roughness cant be 0 or specular explodes
    roughness = clamp(roughness, 0.05, 1.0);

    // hardcoded camera pos for now
    vec3 cameraPosition = vec3(10.0, 1.5, 0.0);

    vec3 V = normalize(cameraPosition - worldPosition);

    // fake lights for now
    vec3 lightPositions[4] =
    {
        vec3(0.0, 4.0, 0.0),
        vec3(-8.0, 3.0, -2.0),
        vec3(8.0, 3.0, -2.0),
        vec3(0.0, 6.0, -12.0)
    };

    // warm-ish colors
    vec3 lightColors[4] =
    {
        vec3(250.0, 240.0, 220.0),
        vec3(220.0, 120.0, 80.0),
        vec3(80.0, 120.0, 220.0),
        vec3(180.0, 180.0, 180.0)
    };

    // base reflectance for non-metals
    vec3 F0 = vec3(0.04);

    // metals use albedo as reflectance
    F0 = mix(F0, albedo, metallic);

    vec3 Lo = vec3(0.0);

    // deferred shading moment
    for (int i = 0; i < 4; i++)
    {
        vec3 L = normalize(lightPositions[i] - worldPosition);

        // halfway vector
        vec3 H = normalize(V + L);

        float distance = length(lightPositions[i] - worldPosition);

        // inverse square attenuation
        float attenuation = 1.0 / (distance * distance);

        vec3 radiance = lightColors[i] * attenuation;

        // cook torrance stuff
        float NDF = distributionGGX(normal, H, roughness);

        float G = geometrySmith(normal, V, L, roughness);

        vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

        vec3 numerator = NDF * G * F;

        float denominator =
            4.0 *
            max(dot(normal, V), 0.0) *
            max(dot(normal, L), 0.0) +
            0.0001;

        vec3 specular = numerator / denominator;

        // energy conservation stuff
        vec3 kS = F;

        vec3 kD = vec3(1.0) - kS;
        kD *= (1.0 - metallic);

        float NdotL = max(dot(normal, L), 0.0);

        vec3 diffuse = kD * albedo / PI;

        Lo += (diffuse + specular) * radiance * NdotL;
    }

    // tiny ambient so shadows arent pitch black
    vec3 ambient = albedo * 0.06;

    vec3 color = ambient + Lo;

    outColor = vec4(color, 1.0);
}