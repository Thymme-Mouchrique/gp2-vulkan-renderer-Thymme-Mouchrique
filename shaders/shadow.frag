 #version 450

layout(binding = 1) uniform sampler2D textures[128];

layout(location = 0) in vec2 fragUV;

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
    if (push.alphaMasked == 1)
    {
        float alpha = texture(textures[push.albedoTextureIndex], fragUV).a;

        if (alpha < push.alphaCutoff)
        {
            discard;
        }
    }
}