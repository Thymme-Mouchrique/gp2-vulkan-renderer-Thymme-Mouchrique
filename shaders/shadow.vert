#version 450

layout(location = 0) in vec3 inPosition;

layout(push_constant) uniform ShadowPushConstants
{
    mat4 lightViewProj;
    mat4 model;
} push;

void main()
{
    gl_Position = push.lightViewProj * push.model * vec4(inPosition, 1.0);
}