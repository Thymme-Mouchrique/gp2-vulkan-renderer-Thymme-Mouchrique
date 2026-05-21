cmake_minimum_required(VERSION 3.20)

project(gp2-vulkan-renderer-Thymme-Mouchrique LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_program(GLSLC glslc REQUIRED)

include(FetchContent)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)

set(TINYGLTF_HEADER_ONLY ON CACHE BOOL "" FORCE)
set(TINYGLTF_INSTALL OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_LOADER_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_GL_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_VALIDATOR OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    tinygltf
    GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
    GIT_TAG v2.9.6
)
FetchContent_Declare(
    vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG v3.1.0
)

FetchContent_MakeAvailable(glfw glm tinygltf vma)

add_executable(${PROJECT_NAME}
    src/main.cpp

    src/Window.h
    src/Window.cpp

    src/Instance.h
    src/Instance.cpp

    src/PhysicalDevice.h
    src/PhysicalDevice.cpp

    src/LogicalDevice.h
    src/LogicalDevice.cpp

    src/VulkanGlobals.h
    src/VulkanGlobals.cpp

    src/SwapChain.h
    src/SwapChain.cpp

    src/Renderer.h
    src/Renderer.cpp

    src/Texture.h
    src/Texture.cpp

    src/Image.h
    src/Image.cpp

    src/Buffer.h
    src/Buffer.cpp

    src/Pipeline.h
    src/Pipeline.cpp

    src/DescriptorManager.h
    src/DescriptorManager.cpp

    src/SyncObjects.h
    src/SyncObjects.cpp

    src/CommandSystem.h
    src/CommandSystem.cpp

    src/Mesh.h
    src/Mesh.cpp

    src/Vertex.h

    src/Camera.h
    src/Camera.cpp

    src/Model.h
    src/Model.cpp
 "src/VulkanAllocator.h" "src/VulkanAllocator.cpp" "src/LightingPipeline.h" "src/LightingPipeline.cpp" "src/LightingDescriptorManager.h" "src/LightingDescriptorManager.cpp" "src/ToneMappingPipeline.h" "src/ToneMappingPipeline.cpp" "src/ToneMappingDescriptorManager.h" "src/ToneMappingDescriptorManager.cpp")

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${vma_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glm
    Vulkan::Vulkan
    tinygltf
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
    TEXTURE_DIR="${CMAKE_SOURCE_DIR}/textures"
    SHADER_DIR="$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
)

set(SHADER_SOURCE_DIR "${CMAKE_SOURCE_DIR}/shaders")
set(COMPILED_SHADER_DIR "${CMAKE_BINARY_DIR}/compiled_shaders")

set(GEOMETRY_VERT_SHADER "${SHADER_SOURCE_DIR}/shader.vert")
set(GEOMETRY_FRAG_SHADER "${SHADER_SOURCE_DIR}/shader.frag")
set(FULLSCREEN_VERT_SHADER "${SHADER_SOURCE_DIR}/fullscreen.vert")
set(LIGHTING_FRAG_SHADER "${SHADER_SOURCE_DIR}/lighting.frag")
set(TONEMAP_FRAG_SHADER "${SHADER_SOURCE_DIR}/tonemap.frag")

set(GEOMETRY_VERT_SPV "${COMPILED_SHADER_DIR}/vert.spv")
set(GEOMETRY_FRAG_SPV "${COMPILED_SHADER_DIR}/frag.spv")
set(FULLSCREEN_VERT_SPV "${COMPILED_SHADER_DIR}/fullscreen.vert.spv")
set(LIGHTING_FRAG_SPV "${COMPILED_SHADER_DIR}/lighting.frag.spv")
set(TONEMAP_FRAG_SPV "${COMPILED_SHADER_DIR}/tonemap.frag.spv")

add_custom_command(
    OUTPUT "${GEOMETRY_VERT_SPV}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
    COMMAND ${GLSLC} "${GEOMETRY_VERT_SHADER}" -o "${GEOMETRY_VERT_SPV}"
    DEPENDS "${GEOMETRY_VERT_SHADER}"
    COMMENT "Compiling geometry vertex shader"
)

add_custom_command(
    OUTPUT "${GEOMETRY_FRAG_SPV}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
    COMMAND ${GLSLC} "${GEOMETRY_FRAG_SHADER}" -o "${GEOMETRY_FRAG_SPV}"
    DEPENDS "${GEOMETRY_FRAG_SHADER}"
    COMMENT "Compiling geometry fragment shader"
)

add_custom_command(
    OUTPUT "${FULLSCREEN_VERT_SPV}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
    COMMAND ${GLSLC} "${FULLSCREEN_VERT_SHADER}" -o "${FULLSCREEN_VERT_SPV}"
    DEPENDS "${FULLSCREEN_VERT_SHADER}"
    COMMENT "Compiling fullscreen vertex shader"
)

add_custom_command(
    OUTPUT "${LIGHTING_FRAG_SPV}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
    COMMAND ${GLSLC} "${LIGHTING_FRAG_SHADER}" -o "${LIGHTING_FRAG_SPV}"
    DEPENDS "${LIGHTING_FRAG_SHADER}"
    COMMENT "Compiling lighting fragment shader"
)

add_custom_command(
    OUTPUT "${TONEMAP_FRAG_SPV}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
    COMMAND ${GLSLC} "${TONEMAP_FRAG_SHADER}" -o "${TONEMAP_FRAG_SPV}"
    DEPENDS "${TONEMAP_FRAG_SHADER}"
    COMMENT "Compiling tonemap fragment shader"
)

add_custom_target(compile_shaders ALL
    DEPENDS
        "${GEOMETRY_VERT_SPV}"
        "${GEOMETRY_FRAG_SPV}"
        "${FULLSCREEN_VERT_SPV}"
        "${LIGHTING_FRAG_SPV}"
        "${TONEMAP_FRAG_SPV}"
)

add_dependencies(${PROJECT_NAME} compile_shaders)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${GEOMETRY_VERT_SPV}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${GEOMETRY_FRAG_SPV}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FULLSCREEN_VERT_SPV}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/fullscreen.vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LIGHTING_FRAG_SPV}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/lighting.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TONEMAP_FRAG_SPV}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/tonemap.frag.spv"
)