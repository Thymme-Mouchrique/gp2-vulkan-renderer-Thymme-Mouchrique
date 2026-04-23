#version 450

layout(binding = 0) uniform UniformBufferObject
{
    float time;
} ubo;

layout(push_constant) uniform PushConstants
{
    float scale;
} pushData;

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec3 inColor;

layout(location = 0) out vec3 fragColor;

void main()
{
    float angle = ubo.time;

    mat2 rotation = mat2(
        cos(angle), -sin(angle),
        sin(angle),  cos(angle)
    );

    vec2 pos = rotation * inPosition;
    pos *= pushData.scale;

    gl_Position = vec4(pos, 0.0, 1.0);

    fragColor = inColor;
}