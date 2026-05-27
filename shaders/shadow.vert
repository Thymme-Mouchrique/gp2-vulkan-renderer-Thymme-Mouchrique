#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inUV;

layout(location = 0) out vec2 fragUV;

layout(push_constant) uniform ShadowPushConstants
{
    mat4 lightViewProj;
    mat4 model;

    int albedoTextureIndex;
    int alphaMasked;
    float alphaCutoff;
    int padding;
} push;

void main()
{
    fragUV = inUV;
    gl_Position = push.lightViewProj * push.model * vec4(inPosition, 1.0);
}