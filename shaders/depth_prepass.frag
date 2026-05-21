#version 450

layout(binding = 1) uniform sampler2D textures[128];

layout(push_constant) uniform PushConstantData
{
    float scale;

    int albedoTextureIndex;
    int metallicRoughnessTextureIndex;
    int normalTextureIndex;

    float metallicFactor;
    float roughnessFactor;

    int hasMetallicRoughnessTexture;
    int hasNormalTexture;

    int alphaMasked;
    float alphaCutoff;
} push;

layout(location = 0) in vec2 fragUV;

void main()
{
    if (push.alphaMasked == 1)
    {
        float alpha = texture(textures[push.albedoTextureIndex], fragUV).a;

        if (alpha < push.alphaCutoff)
        {
            discard;
        }
    }
}