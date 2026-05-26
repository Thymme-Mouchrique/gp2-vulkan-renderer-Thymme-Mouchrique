#version 450

layout(binding = 0) uniform samplerCube environmentMap;

layout(push_constant) uniform PushConstants
{
    int faceIndex;
} push;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

vec3 GetDirection(int face, vec2 uv)
{
    uv = uv * 2.0 - 1.0;

    if (face == 0)
        return normalize(vec3(1.0, -uv.y, -uv.x));

    if (face == 1)
        return normalize(vec3(-1.0, -uv.y, uv.x));

    if (face == 2)
        return normalize(vec3(uv.x, 1.0, uv.y));

    if (face == 3)
        return normalize(vec3(uv.x, -1.0, -uv.y));

    if (face == 4)
        return normalize(vec3(uv.x, -uv.y, 1.0));

    return normalize(vec3(-uv.x, -uv.y, -1.0));
}

void main()
{
    vec2 uv = gl_FragCoord.xy / vec2(64.0, 64.0);

    vec3 normal = GetDirection(push.faceIndex, uv);

    vec3 up = vec3(0.0, 1.0, 0.0);

    vec3 right = normalize(cross(up, normal));

    up = normalize(cross(normal, right));

    vec3 irradiance = vec3(0.0);

    float sampleDelta = 0.025;
    float sampleCount = 0.0;

    for (float phi = 0.0; phi < 2.0 * PI; phi += sampleDelta)
    {
        for (float theta = 0.0; theta < 0.5 * PI; theta += sampleDelta)
        {
            vec3 tangentSample = vec3(sin(theta) * cos(phi),sin(theta) * sin(phi), cos(theta));

            vec3 sampleVec =
                tangentSample.x * right +
                tangentSample.y * up +
                tangentSample.z * normal;

            irradiance +=
                texture(environmentMap, sampleVec).rgb *
                cos(theta) *
                sin(theta);

            sampleCount += 1.0;
        }
    }

    irradiance = PI * irradiance * (1.0 / sampleCount);

    outColor = vec4(irradiance, 1.0);
}