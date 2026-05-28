cmake_minimum_required(VERSION 3.20)

project(gp2-vulkan-renderer-Thymme-Mouchrique LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

find_program(GLSLC glslc HINTS "$ENV{VULKAN_SDK}/Bin")

if (NOT GLSLC)
    message(FATAL_ERROR "glslc not found. Install Vulkan SDK and make sure VULKAN_SDK is set.")
endif()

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
    src/RendererTypes.h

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

    src/VulkanAllocator.h
    src/VulkanAllocator.cpp

    src/LightingPipeline.h
    src/LightingPipeline.cpp

    src/LightingDescriptorManager.h
    src/LightingDescriptorManager.cpp

    src/ToneMappingPipeline.h
    src/ToneMappingPipeline.cpp

    src/ToneMappingDescriptorManager.h
    src/ToneMappingDescriptorManager.cpp

    src/DepthPrepassPipeline.h
    src/DepthPrepassPipeline.cpp

    src/LightingSystem.h
    src/LightingSystem.cpp

    src/CubeMesh.h
    src/CubeMesh.cpp

    src/CubeMapPipeline.h
    src/CubeMapPipeline.cpp

    src/CubeMapDescriptorManager.h
    src/CubeMapDescriptorManager.cpp

    src/ShadowSystem.h
    src/ShadowSystem.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${vma_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glm::glm
    Vulkan::Vulkan
    tinygltf
)

# Runtime paths. These are relative to the executable working directory.
# Do NOT put CMAKE_SOURCE_DIR, CMAKE_BINARY_DIR, or TARGET_FILE_DIR here.
target_compile_definitions(${PROJECT_NAME} PRIVATE
    ASSET_DIR="assets"
    TEXTURE_DIR="textures"
    SHADER_DIR="shaders"
)

# Make Visual Studio launch from the executable folder.
# This makes relative paths work when pressing Run in the IDE.
set_target_properties(${PROJECT_NAME} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)

set(SHADER_SOURCE_DIR "${CMAKE_SOURCE_DIR}/shaders")
set(COMPILED_SHADER_DIR "${CMAKE_BINARY_DIR}/compiled_shaders")

set(SHADER_INPUTS
    "${SHADER_SOURCE_DIR}/shader.vert"
    "${SHADER_SOURCE_DIR}/shader.frag"

    "${SHADER_SOURCE_DIR}/depth_prepass.vert"
    "${SHADER_SOURCE_DIR}/depth_prepass.frag"

    "${SHADER_SOURCE_DIR}/fullscreen.vert"
    "${SHADER_SOURCE_DIR}/lighting.frag"
    "${SHADER_SOURCE_DIR}/tonemap.frag"

    "${SHADER_SOURCE_DIR}/cubemap.vert"
    "${SHADER_SOURCE_DIR}/equirect_to_cubemap.frag"
    "${SHADER_SOURCE_DIR}/irradiance_convolution.frag"

    "${SHADER_SOURCE_DIR}/shadow.vert"
    "${SHADER_SOURCE_DIR}/shadow.frag"
)

set(SHADER_OUTPUTS
    "${COMPILED_SHADER_DIR}/vert.spv"
    "${COMPILED_SHADER_DIR}/frag.spv"

    "${COMPILED_SHADER_DIR}/depth_prepass.vert.spv"
    "${COMPILED_SHADER_DIR}/depth_prepass.frag.spv"

    "${COMPILED_SHADER_DIR}/fullscreen.vert.spv"
    "${COMPILED_SHADER_DIR}/lighting.frag.spv"
    "${COMPILED_SHADER_DIR}/tonemap.frag.spv"

    "${COMPILED_SHADER_DIR}/cubemap.vert.spv"
    "${COMPILED_SHADER_DIR}/equirect_to_cubemap.frag.spv"
    "${COMPILED_SHADER_DIR}/irradiance_convolution.frag.spv"

    "${COMPILED_SHADER_DIR}/shadow.vert.spv"
    "${COMPILED_SHADER_DIR}/shadow.frag.spv"
)

list(LENGTH SHADER_INPUTS SHADER_COUNT)
math(EXPR SHADER_LAST_INDEX "${SHADER_COUNT} - 1")

foreach(INDEX RANGE ${SHADER_LAST_INDEX})
    list(GET SHADER_INPUTS ${INDEX} SHADER_INPUT)
    list(GET SHADER_OUTPUTS ${INDEX} SHADER_OUTPUT)

    get_filename_component(SHADER_NAME "${SHADER_INPUT}" NAME)

    add_custom_command(
        OUTPUT "${SHADER_OUTPUT}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
        COMMAND ${GLSLC} "${SHADER_INPUT}" -o "${SHADER_OUTPUT}"
        DEPENDS "${SHADER_INPUT}"
        COMMENT "Compiling ${SHADER_NAME}"
        VERBATIM
    )
endforeach()

add_custom_target(compile_shaders ALL
    DEPENDS ${SHADER_OUTPUTS}
)

add_dependencies(${PROJECT_NAME} compile_shaders)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/vert.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/depth_prepass.vert.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/depth_prepass.vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/depth_prepass.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/depth_prepass.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/fullscreen.vert.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/fullscreen.vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/lighting.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/lighting.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/tonemap.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/tonemap.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/cubemap.vert.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/cubemap.vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/equirect_to_cubemap.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/equirect_to_cubemap.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/irradiance_convolution.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/irradiance_convolution.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/shadow.vert.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/shadow.vert.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${COMPILED_SHADER_DIR}/shadow.frag.spv"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/shadow.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"

    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/textures"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"
)