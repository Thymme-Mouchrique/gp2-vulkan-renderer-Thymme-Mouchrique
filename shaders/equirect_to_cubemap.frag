#version 450

layout(binding = 0) uniform sampler2D equirectangularMap;

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform PushConstants
{
    int faceIndex;
} pushConstants;

const float PI = 3.14159265359;

vec3 GetDirection(vec2 uv, int face)
{
    uv = uv * 2.0 - 1.0;

    if (face == 0)        // +X
        return normalize(vec3( 1.0, -uv.y, -uv.x));
    else if (face == 1)   // -X
        return normalize(vec3(-1.0, -uv.y,  uv.x));
    else if (face == 2)   // +Y
        return normalize(vec3( uv.x,  1.0,  uv.y));
    else if (face == 3)   // -Y
        return normalize(vec3( uv.x, -1.0, -uv.y));
    else if (face == 4)   // +Z
        return normalize(vec3( uv.x, -uv.y,  1.0));
    else                  // -Z
        return normalize(vec3(-uv.x, -uv.y, -1.0));
}

vec2 SampleSphericalMap(vec3 direction)
{
    vec2 uv = vec2(
        atan(direction.z, direction.x),
        asin(direction.y)
    );

    uv *= vec2(0.1591, 0.3183); // 1/(2 pi) &  1/pi
    uv += 0.5;

    return uv;
}

void main()
{
    vec3 dir = GetDirection(inUV, pushConstants.faceIndex);
    vec2 uv = SampleSphericalMap(dir);
    vec3 color = texture(equirectangularMap, uv).rgb;
    outColor = vec4(color, 1.0);
}
