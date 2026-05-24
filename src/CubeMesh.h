#pragma once

#include "Mesh.h"
#include "VulkanAllocator.h"

class CubeMesh
{
public:
    static Mesh Create(VulkanAllocator& allocator);
};