#version 450

layout(binding = 1) uniform sampler2D textures[128];

layout(push_constant) uniform PushConstants
{
    float scale;
    int textureIndex;
} pushData;

layout(location = 1) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = texture(textures[pushData.textureIndex], fragUV);
}