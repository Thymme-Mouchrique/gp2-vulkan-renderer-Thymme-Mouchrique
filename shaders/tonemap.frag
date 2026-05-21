#version 450

layout(location = 0) in vec2 fragUV;

layout(binding = 0) uniform sampler2D hdrColor;

layout(location = 0) out vec4 outColor;

vec3 reinhardToneMap(vec3 color)
{
    return color / (color + vec3(1.0));
}

void main()
{
    vec3 hdr = texture(hdrColor, fragUV).rgb;

    hdr *= 0.6;

    vec3 mapped = reinhardToneMap(hdr);

    outColor = vec4(mapped, 1.0);
}