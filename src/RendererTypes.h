#pragma once

#include "glm/glm.hpp"

struct UniformBufferObject
{
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};

struct ToneMappingPushConstants
{
    float exposure = 1.0f;
    int debugMode;
    int padding0;
    int padding1;
};

struct PushConstantData
{
    float scale = 1.0f;

    int albedoTextureIndex = 0;
    int metallicRoughnessTextureIndex = 0;
    int normalTextureIndex = 0;

    float metallicFactor = 1.0f;
    float roughnessFactor = 1.0f;

    int hasMetallicRoughnessTexture = 0;
    int hasNormalTexture = 0;

    int alphaMasked = 0;
    float alphaCutoff = 0.5f;
};

struct LightingPushConstants
{
    float iblFactor = 0.15f;
    int debugMode = 0;
    int padding0 = 0;
    int padding1 = 0;
};

struct ShadowPushConstants
{
    glm::mat4 lightViewProj;
    glm::mat4 model;

    int albedoTextureIndex = 0;
    int alphaMasked = 0;
    float alphaCutoff = 0.5f;
    int padding = 0;
};