#version 450

layout(binding = 0) uniform sampler2D hdrImage;

layout(push_constant) uniform PushConstants
{
    float exposure;
    int debugMode;
    int padding0;
    int padding1;
} pushConstants;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

vec3 ACESFilm(vec3 x)
{
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;

    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 hdrColor = texture(hdrImage, fragUV).rgb;

    if (pushConstants.debugMode != 0)
    {
        outColor = vec4(hdrColor, 1.0);
        return;
    }

    hdrColor *= pushConstants.exposure;

    vec3 mapped = ACESFilm(hdrColor);
    
    mapped = pow(mapped, vec3(1.0 / 2.2));

    outColor = vec4(mapped, 1.0);
}